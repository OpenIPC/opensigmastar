#ifndef _CHIP_COMMON_ISPMID_PUB_MI_ISP_GENERAL_H_
#define _CHIP_COMMON_ISPMID_PUB_MI_ISP_GENERAL_H_

#include "../../ispalgo/hal/infinity6e/inc/camalgo/iq_apiset.h"

typedef struct
{
    MI_U8 uAvgR;
    MI_U8 uAvgG;
    MI_U8 uAvgB;
} MI_ISP_AWB_AVGS;

typedef struct
{
    MI_U32 nBlkX;
    MI_U32 nBlkY;
    MI_ISP_AWB_AVGS nAvg[11520];
} MI_ISP_AWB_HW_STATISTICS_t;

#endif
