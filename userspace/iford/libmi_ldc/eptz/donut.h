#ifndef _DONUT_H_
#define _DONUT_H_

#include "eptz.h"

int donut_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para);

int donut_parameter_set(int v_index, int r_inside, int r_outside, int theta_start, int theta_end, int out_rot, float fc, eptz_data *apteptzData);

int donut_calculate(int r_inside, int r_outside, int theta_start, int theta_end, eptz_data *apteptzData);

int donut_process(int r_inside, int r_outside, int theta_start, int theta_end, eptz_data *apteptzData);

int donut_map_gen(eptz_data *apteptzData);

void donut_coordination_Pto3D(int x, int y, pointQ15 *mc_Q15, mode_const *aptconst);

float thetaMaping(float theta, float start, float end);

int donut_mode_const_set(mode_const *aptconst, eptz_data *apteptzData);

void donut_coordination_3DtoP(Q15 x_Q15, Q15 y_Q15, Q15 z_Q15, pointQ15 *xy_Q15, mode_const *aptconst);

int donut_check_point(int x, int y, int w, int h, Q15 xc_Q15, Q15 yc_Q15, eptz_data *apteptzData, mode_const *aptconst);

#endif
