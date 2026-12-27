#ifndef _ISP_INIT_H_
#define _ISP_INIT_H_

#include "cam_os_wrapper.h"

void  DRV_ISP_ClkInit(u32 dev, s32 clkIdx);
void  DRV_ISP_ClkDeInit(u32 dev);
int   DRV_ISP_ModuleDriverInit(void);
int   DRV_ISP_ModuleDriverExit(void);
void *DRV_ISP_ModuleGetClkDev(u32 dev);

#endif
