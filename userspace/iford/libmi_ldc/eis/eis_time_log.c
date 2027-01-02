#include "eis_time_log.h"

void time_log_analys(long long time, int index, eis_time_log_t *log)
{
    if (log->max_time < time)
    {
        log->max_time = time;
        log->max_index = index;
    }
    if (time < log->min_time)
    {
        log->min_time = time;
        log->min_index = index;
    }
    log->avg_time = (log->avg_time + time) >> 1;
}
