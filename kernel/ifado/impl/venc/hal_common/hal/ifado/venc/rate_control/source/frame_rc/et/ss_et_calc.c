#include "ss_et_calc.h"

int ss_et_calc_avg_cost(long long unsigned int total_cost, unsigned int total_num)
{
    int avg_cost = (total_cost + (total_num >> 1)) / total_num;

    return avg_cost < 0xfffffff ? avg_cost : 0xfffffff;
}
