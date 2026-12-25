#include "ss_calc_bw.h"

const unsigned int level_bw_table[16] = {
    16384, 1000, 1050, 1100, 1150, 1200, 1250, 1300, 1350, 1400, 1450, 1500, 1550, 1600, 1700, 1800,
};

static int ss_clamp(int value, int low, int high)
{
    if (value > high)
    {
        value = high;
    }
    if (value < low)
    {
        value = low;
    }
    return value;
}

unsigned int ss_bw_calc_frame_lvl_dsr(bw_params_t *params, int bw, int bw_level)
{
    int          bw_thres    = level_bw_table[bw_level];
    unsigned int dsr_y       = params->lastSrRange;
    int          disableFlag = bw_thres == 16384;

    if (!disableFlag)
    {
        if (bw > bw_thres)
        {
            dsr_y >>= 1;
        }
        else if (bw <= bw_thres * 4 / 5)
        {
            dsr_y += 8;
        }
    }
    return ss_clamp(dsr_y, 16, 48) & ~7;
}
