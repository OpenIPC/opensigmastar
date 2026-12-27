#ifndef _DRV_SENSOR_OS_H_
#define _DRV_SENSOR_OS_H_

#include "cam_os_wrapper.h"

#ifndef unlikely
#define unlikely(x) __builtin_expect(!!(x), 0)
#endif

int DRV_SENSOR_OfPropertyReadU32(const char *propname, u32 *out_value);

int DRV_SENSOR_OfPropertyReadU32Array(const char *propname, u32 *out_values, unsigned int sz);

void *DRV_SENSOR_IfModuleGetDev(void);

void SensorWARN_ON(void);

void *DRV_CSI_SensorIoremap(u32 addr, u32 size);

void DRV_CSI_SensorIoUnmap(void *addr);

#endif
