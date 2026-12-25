#ifndef _BYPASS_H_
#define _BYPASS_H_

#include "eptz.h"

int bypass_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para);

int bypass_parameter_set(int v_index, int out_rot, eptz_data *apteptzData);

int bypass_calculate(eptz_data *apteptzData);

int bypass_process(eptz_data *apteptzData);

int bypass_map_gen(eptz_data *apteptzData);

#endif
