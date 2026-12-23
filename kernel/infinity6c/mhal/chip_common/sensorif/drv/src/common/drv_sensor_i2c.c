#include "cam_os_wrapper.h"
#include "../../../../../../driver/SensorDriver/drv/pub/sensor_i2c_api.h"
#include "../../../../../../driver/SensorDriver/drv/pub/sensor_spi_api.h"
#include "../../../../../../driver/SensorDriver/drv/pub/drv_ms_cus_sensor.h"
#include "../../../hal/infinity6c/inc/hal_sensor_if.h"
#include "../../inc/drv_sensor_i2c.h"

extern s32 WriteRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 value, ISP_I2C_FMT fmt);
extern s32 WriteRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, void *value, s32 len, ISP_I2C_FMT fmt);
extern s32 ReadRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, void *value, s32 len, ISP_I2C_FMT fmt);
extern s32 ReadRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 *val, ISP_I2C_FMT fmt);

s32 DrvSensorI2COpen(struct _i2c_handle_t *handle, app_i2c_cfg *cfg);
s32 DrvSensorI2CWrite(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, u16 reg, u16 data);
s32 DrvSensorI2CRead(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, u16 reg, volatile u16 *data);
s32 DrvSensorI2CArrayWrite(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, u32 len);
s32 DrvSensorI2CBurstWrite(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, u32 len);
s32 DrvSensorI2CBurstRead(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, u32 len);
s32 DrvSensorI2CArrayRead(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, u32 len);
s32 DrvSensorI2CClose(struct _i2c_handle_t *handle);

static inline u32 _GetLaneNum(ms_cus_sensor *pSensor)
{
    if (pSensor->sif_bus == CUS_SENIF_BUS_MIPI)
        return pSensor->interface_attr.attr_mipi.mipi_lane_num;
    return 1;
}

s32 DrvSensorI2COpen(struct _i2c_handle_t *handle, app_i2c_cfg *cfg)
{
    return 0;
}

s32 DrvSensorI2CWrite(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, u16 reg, u16 data)
{
    ms_cus_sensor *pSensor = (ms_cus_sensor *)handle->pdata;
    u32 num_lane = _GetLaneNum(pSensor);

    return WriteRegisterPair(HalSensorGetI2CMaster(handle->nSensorID, pSensor->sif_bus, num_lane), cfg->address, reg, data, cfg->fmt);
}

s32 DrvSensorI2CRead(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, u16 reg, volatile u16 *data)
{
    ms_cus_sensor *pSensor = (ms_cus_sensor *)handle->pdata;
    u32 num_lane = _GetLaneNum(pSensor);

    return ReadRegisterPair(HalSensorGetI2CMaster(handle->nSensorID, pSensor->sif_bus, num_lane), cfg->address, reg, (u16 *)data, cfg->fmt);
}

s32 DrvSensorI2CArrayWrite(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, u32 len)
{
    u32 i, ret;
    ms_cus_sensor *pSensor = (ms_cus_sensor *)handle->pdata;
    u32 num_lane = _GetLaneNum(pSensor);

    for (i = 0; i < len; i++)
    {
        ret = WriteRegisterPair(HalSensorGetI2CMaster(handle->nSensorID, pSensor->sif_bus, num_lane), cfg->address, pdata[i].reg, pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }
    return 0;
}

s32 DrvSensorI2CBurstWrite(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, u32 len)
{
    ms_cus_sensor *pSensor = (ms_cus_sensor *)handle->pdata;
    u32 num_lane = _GetLaneNum(pSensor);

    return WriteRegisterBurst(HalSensorGetI2CMaster(handle->nSensorID, pSensor->sif_bus, num_lane), cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

s32 DrvSensorI2CBurstRead(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, u32 len)
{
    ms_cus_sensor *pSensor = (ms_cus_sensor *)handle->pdata;
    u32 num_lane = _GetLaneNum(pSensor);

    return ReadRegisterBurst(HalSensorGetI2CMaster(handle->nSensorID, pSensor->sif_bus, num_lane), cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

s32 DrvSensorI2CArrayRead(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, u32 len)
{
    u32 i, ret;
    ms_cus_sensor *pSensor = (ms_cus_sensor *)handle->pdata;
    u32 num_lane = _GetLaneNum(pSensor);

    for (i = 0; i < len; i++)
    {
        ret = ReadRegisterPair(HalSensorGetI2CMaster(handle->nSensorID, pSensor->sif_bus, num_lane), cfg->address, pdata[i].reg, &pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }
    return 0;
}

s32 DrvSensorI2CClose(struct _i2c_handle_t *handle)
{
    return 0;
}

s32 DrvSensorI2CAttach(u32 nCamID, i2c_handle_t *i2c_bus)
{
    s32 ret = 0;

    i2c_bus->nSensorID = nCamID;
    i2c_bus->i2c_open = DrvSensorI2COpen;
    i2c_bus->i2c_tx = DrvSensorI2CWrite;
    i2c_bus->i2c_rx = DrvSensorI2CRead;
    i2c_bus->i2c_array_tx = DrvSensorI2CArrayWrite;
    i2c_bus->i2c_array_rx = DrvSensorI2CArrayRead;
    i2c_bus->i2c_burst_tx = DrvSensorI2CBurstWrite;
    i2c_bus->i2c_burst_rx = DrvSensorI2CBurstRead;
    i2c_bus->i2c_close = DrvSensorI2CClose;
    return ret;
}
