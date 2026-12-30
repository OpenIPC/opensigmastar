#ifndef _MI_ISP_GENERAL_H_
#define _MI_ISP_GENERAL_H_


typedef struct
{
    unsigned char uAvgR;
    unsigned char uAvgG;
    unsigned char uAvgB;
} MI_ISP_AWB_AVGS;

typedef struct
{
    unsigned int nBlkX;
    unsigned int nBlkY;
    MI_ISP_AWB_AVGS nAvg[11520];
} MI_ISP_AWB_HW_STATISTICS_t;

#endif
