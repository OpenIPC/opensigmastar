#ifndef _MHAL_CHIP_COMMON_SENSORIF_DRV_INC_DRV_SENSOR_SPI_H_
#define _MHAL_CHIP_COMMON_SENSORIF_DRV_INC_DRV_SENSOR_SPI_H_

#include "../../../../../driver/SensorDriver/drv/pub/sensor_spi_api.h"
#include "cam_os_wrapper.h"

s32 DrvSensorSPIAttach(u32 nCamID, spi_handle_t *spi_bus);

#endif
