#ifndef _DRV_ISP_LOG_H_
#define _DRV_ISP_LOG_H_


#include "isp_sys_common.h"

extern int g_ispLogLevel;

void DRV_ISP_LogSetPoint(int point, int enable);

bool DRV_ISP_LogGetPoint(int point);

#endif
