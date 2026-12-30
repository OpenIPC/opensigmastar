#ifndef _MHAL_CHIP_COMMON_SENSORIF_HAL_INFINITY6B0_INC_HAL_SENSOR_IF_H_
#define _MHAL_CHIP_COMMON_SENSORIF_HAL_INFINITY6B0_INC_HAL_SENSOR_IF_H_


unsigned int HalSensorPatchCropStartX(unsigned int nStartX);

int HalSensorSetI2CMaster(unsigned int nGroup, unsigned int nI2CMaster);

int HalSensorGetI2CMaster(unsigned int nGroup);

#endif
