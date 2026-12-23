#include "cam_os_wrapper.h"
#include "../../../../../../driver/SensorDriver/drv/pub/sensor_i2c_api.h"
#include "../../inc/drv_sensor_spi.h"

extern s32 WriteRegisterPair_SPI(u16 nr, u16 reg, u16 value, app_spi_cfg *cfg);
extern s32 ReadRegisterPair_SPI(u16 nr, u16 reg, u16 *val, app_spi_cfg *cfg);

s32 DrvSensorSPIOpen0(struct _spi_handle_t *handle, app_spi_cfg *cfg);
s32 DrvSensorSPIWrite0(struct _spi_handle_t *handle, app_spi_cfg *cfg, u16 reg, u16 data);
s32 DrvSensorSPIRead0(struct _spi_handle_t *handle, app_spi_cfg *cfg, u16 reg, volatile u16 *data);
s32 DrvSensorSPIClose0(struct _spi_handle_t *handle);

s32 DrvSensorSPIOpen0(struct _spi_handle_t *handle, app_spi_cfg *cfg)
{
    return 0;
}

s32 DrvSensorSPIWrite0(struct _spi_handle_t *handle, app_spi_cfg *cfg, u16 reg, u16 data)
{
    return WriteRegisterPair_SPI(0, reg, data, cfg);
}

s32 DrvSensorSPIRead0(struct _spi_handle_t *handle, app_spi_cfg *cfg, u16 reg, volatile u16 *data)
{
    return ReadRegisterPair_SPI(0, reg, (u16 *)data, cfg);
}

s32 DrvSensorSPIClose0(struct _spi_handle_t *handle)
{
    return 0;
}

s32 DrvSensorSPIAttach(u32 nCamID, spi_handle_t *spi_bus)
{
    s32 ret = 0;

    spi_bus->nSensorID = nCamID;
    spi_bus->spi_open = DrvSensorSPIOpen0;
    spi_bus->spi_tx = DrvSensorSPIWrite0;
    spi_bus->spi_rx = DrvSensorSPIRead0;
    spi_bus->spi_close = DrvSensorSPIClose0;
    return ret;
}
