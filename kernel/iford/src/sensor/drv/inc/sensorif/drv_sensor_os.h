#ifndef _IMPL_SENSOR_DRV_INC_SENSORIF_DRV_SENSOR_OS_H_
#define _IMPL_SENSOR_DRV_INC_SENSORIF_DRV_SENSOR_OS_H_

#include "cam_os_wrapper.h"

int SensorOfPropertyReadU32(const char *propname, u32 *out_value);

int SensorOfPropertyReadU32Array(const char *propname, u32 *out_values, u32 u32Size);

void *sensorif_module_get_dev(void);

void SensorWARN_ON(void);

void *SensorIoremap(u32 addr, u32 size);

void SensorIoUnmap(void *addr);

unsigned int SensorNumMaxGet(void);

#endif
