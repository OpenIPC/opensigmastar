#ifndef _DOORBELL_H_
#define _DOORBELL_H_

#include "eptz.h"

int doorbell_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para);

int doorbell_parameter_set(int view_index, mi_eptz_doorbell *aptdoorbell, eptz_data *apteptzData);

int doorbell_calculate(mi_eptz_doorbell *aptdoorbell, eptz_data *apteptzData);

int doorbell_process(mi_eptz_doorbell *aptdoorbell, eptz_data *apteptzData);

int doorbell_map_gen(eptz_data *apteptzData);

#endif
