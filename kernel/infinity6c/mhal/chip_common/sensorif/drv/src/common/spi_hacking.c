#include "cam_os_wrapper.h"
#include "../../../../../../driver/SensorDriver/drv/pub/sensor_spi_api.h"

s32 WriteRegisterPair_SPI(u16 nr, u16 reg, u16 value, app_spi_cfg *cfg);
s32 ReadRegisterPair_SPI(u16 nr, u16 reg, u16 *val, app_spi_cfg *cfg);

s32 WriteRegisterPair_SPI(u16 nr, u16 reg, u16 value, app_spi_cfg *cfg)
{
    CamOsPrintf("SPI-%d NOT Support Config\n", nr);
    return -1;
}
EXPORT_SYMBOL(WriteRegisterPair_SPI);

s32 ReadRegisterPair_SPI(u16 nr, u16 reg, u16 *val, app_spi_cfg *cfg)
{
    return 0;
}
EXPORT_SYMBOL(ReadRegisterPair_SPI);
