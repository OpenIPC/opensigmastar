#ifndef _EIS_TIME_LOG_H_
#define _EIS_TIME_LOG_H_

typedef struct
{
    long long max_time;
    long long min_time;
    long long avg_time;
    int max_index;
    int min_index;
} eis_time_log_t;

void time_log_analys(long long time, int index, eis_time_log_t *log);

#endif
