#ifndef _DRV_CSI_OS_H_
#define _DRV_CSI_OS_H_

#include "cam_os_wrapper.h"

void *DRV_CSI_ModuleGetDev(void);

void *DRV_CSI_SensorIoremap(u32 addr, u32 size);

void DRV_CSI_SensorIoUnmap(void *addr);

#endif
