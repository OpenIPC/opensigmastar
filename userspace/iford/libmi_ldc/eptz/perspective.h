#ifndef _PERSPECTIVE_H_
#define _PERSPECTIVE_H_

#include "eptz.h"

int perspective_out_init(eptz_data *aptData, mi_eptz_para *aptpara);

int perspective_parameter_set(int view_index, float *m33, eptz_data *aptData);

int perspective_process(int *m33, eptz_data *aptData);

int perspective_map_gen(eptz_data *aptData);

#endif
