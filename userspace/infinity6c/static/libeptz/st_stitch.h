#ifndef _ST_STITCH_H_
#define _ST_STITCH_H_

#include "eptz.h"

int st_stitch_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para);

int st_stitch_parameter_set(int view_index, eptz_data *StStitchData);

int st_stitch_map_gen(eptz_data *StStitchData, ldc_bin_mi_cfg *aptldc_bin_cfg, ldc_bin_info *ldc_bin_result);

int st_stitch_map_read(eptz_data *apterpData);

int st_stitch_map_float2Q15(float *apmapx_f32, float *apmapy_f32, Q15 *apmapx_Q15, Q15 *apmapy_Q15, eptz_data *aptmap2binData);

int st_stitch_map_selection(int f_index, eptz_data *apterp_data);

int st_stitch_process(int f_index, eptz_data *StStitchData);

#endif
