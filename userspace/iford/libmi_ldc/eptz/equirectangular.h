#ifndef _EQUIRECTANGULAR_H_
#define _EQUIRECTANGULAR_H_

#include "eptz.h"

int erp_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para);

int erp_parameter_set(int view_index, int pan, int tilt, int rot, float zoom_h, float zoom_v, int out_rot, float fc, int distort_intensity, eptz_data *apterpData);

int erp_calculate(int pan, int tilt, int rot, float zoom_h, float zoom_v, eptz_data *apterpData);

int erp_process(int pan, int tilt, int rot, float zoom_h, float zoom_v, eptz_data *apterpData);

int erp_map_gen(eptz_data *apterpData);

void erp_coordination_Rto3D(int x, int y, pointQ15 *mc_Q15, mode_const *aptconst);

void erp_coordination_3DtoERP(Q15 x_Q15, Q15 y_Q15, Q15 z_Q15, pointQ15 *xy_Q15, mode_const *aptconst);

int erp_mode_const_set(mode_const *aptconst, eptz_data *apterpData);

int erp_check_point(int x, int y, int w, int h, Q15 xc_Q15, Q15 yc_Q15, eptz_data *apterpData, mode_const *aptconst);

#endif
