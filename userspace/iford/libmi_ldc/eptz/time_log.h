#ifndef _TIME_LOG_H_
#define _TIME_LOG_H_

#include "mi_eptz_linux.h"

struct _time_log_handle_t
{
    long long int time_log_lab[7][45];
    int frm_index;
    char frm_time_dump;
    long long int one_frm_time[6][45];
    long long int total_frm_time[6];
    long long int avg_frm_time[6];
    long long int max_frm_time[6];
    int max_frm_index[6];
};

typedef struct _time_log_handle_t time_log_handle_t;

void time_log_set(time_log_handle_t *apthandle, int lable_index);

mi_eptz_err time_log_init(time_log_handle_t *apthandle);

mi_eptz_err time_log_show(time_log_handle_t *apthandle);

#endif
