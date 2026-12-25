#ifndef _STITCH_H_
#define _STITCH_H_

#include "eptz.h"

int stitch_get_buffer_info(mi_eptz_config_param *aptconfig_para);

eptz_data *stitch_get_buffer_ptr(unsigned char *apucWorking_buf_ptr, int alWorking_buf_len, mi_eptz_config_param *aptconfig_para);

int stitch_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para);

int stitch_parameter_set(int view_index, int pan, int tilt, float zoom_h, float zoom_v, eptz_data *apterpData);

int stitch_map_gen(eptz_data *apterpData, ldc_bin_mi_cfg *aptldc_bin_cfg, ldc_bin_info *ldc_bin_result);

int stitch_calculate_width_matrix(int f_index, int *fx_index, int alpan, int altilt, float afzoom_h, float afzoom_v, eptz_data *apterp_data);

int stitch_process(int f_index, int *fx_index, int alpan, int altilt, float afzoom_h, float afzoom_v, eptz_data *apterpData);

#endif
