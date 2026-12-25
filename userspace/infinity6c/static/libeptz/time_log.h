#ifndef _TIME_LOG_H_
#define _TIME_LOG_H_

struct _time_log_handle_t
{
    long long time_log_lab[7][45];
    int frm_index;
    char frm_time_dump;
    long long one_frm_time[6][45];
    long long total_frm_time[6];
    long long avg_frm_time[6];
    long long max_frm_time[6];
    int max_frm_index[6];
};

typedef struct _time_log_handle_t time_log_handle_t;

void time_log_set(int lable_index);

void time_log_init(time_log_handle_t *apthandle);

void time_log_show(time_log_handle_t *apthandle);

#endif
