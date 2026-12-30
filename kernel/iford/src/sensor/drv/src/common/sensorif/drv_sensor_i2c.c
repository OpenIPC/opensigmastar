#include "cam_os_wrapper.h"
#include "sensor/sensor_i2c_api.h"
#include "sensor/drv_ss_cus_sensor.h"
#include "../../../../hal/pub/hal_sensor_if_pub.h"
#include "../../../inc/sensorif/drv_sensor_i2c.h"
#include "../../../inc/sensorif/i2c_hacking.h"

s32 _DrvSensorGetI2CMaster(struct _i2c_handle_t *handle);
MS_S32 DRV_SENSOR_I2C_Open(struct _i2c_handle_t *handle, app_i2c_cfg *cfg);
MS_S32 DRV_SENSOR_I2C_Write(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, MS_U16 reg, MS_U16 data);
MS_S32 DRV_SENSOR_I2C_Read(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, MS_U16 reg, volatile MS_U16 *data);
MS_S32 DRV_SENSOR_I2C_ArrayWrite(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, MS_U32 len);
MS_S32 DRV_SENSOR_I2C_BurstWrite(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, MS_U32 len);
MS_S32 DRV_SENSOR_I2C_BurstRead(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, MS_U32 len);
MS_S32 DRV_SENSOR_I2C_ArrayRead(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, MS_U32 len);
MS_S32 DRV_SENSOR_I2C_Close(struct _i2c_handle_t *handle);

static u32 _GetLaneNum(ss_cus_sensor *pSensor)
{
    if (pSensor->sif_bus == CUS_SENIF_BUS_MIPI)
        return pSensor->interface_attr.attr_mipi.mipi_lane_num;
    else if (pSensor->sif_bus == CUS_SENIF_BUS_LVDS)
        return pSensor->interface_attr.attr_lvds.lvds_lane_num;
    else
        return 1;
}

s32 _DrvSensorGetI2CMaster(struct _i2c_handle_t *handle)
{
    ss_cus_sensor *pSensor = (ss_cus_sensor *)handle->pdata;

    return HalSensorGetI2CMaster(handle->nSensorID, pSensor->sif_bus, _GetLaneNum(pSensor));
}

MS_S32 DRV_SENSOR_I2C_Open(struct _i2c_handle_t *handle, app_i2c_cfg *cfg)
{
    return 0;
}

MS_S32 DRV_SENSOR_I2C_Write(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, MS_U16 reg, MS_U16 data)
{
    if (_DrvSensorGetI2CMaster(handle) < 0)
        return -1;

    return I2C_HACKING_I2CWriteRegisterPair(_DrvSensorGetI2CMaster(handle), cfg->address, reg, data, cfg->fmt);
}

MS_S32 DRV_SENSOR_I2C_Read(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, MS_U16 reg, volatile MS_U16 *data)
{
    if (_DrvSensorGetI2CMaster(handle) < 0)
        return -1;

    return I2C_HACKING_I2CReadRegisterPair(_DrvSensorGetI2CMaster(handle), cfg->address, reg, (u16 *)data, cfg->fmt);
}

MS_S32 DRV_SENSOR_I2C_ArrayWrite(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, MS_U32 len)
{
    MS_U32 i, ret;

    if (_DrvSensorGetI2CMaster(handle) < 0)
        return -1;

    for (i = 0; i < len; i++)
    {
        ret = I2C_HACKING_I2CWriteRegisterPair(_DrvSensorGetI2CMaster(handle), cfg->address, pdata[i].reg, pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }

    return 0;
}

MS_S32 DRV_SENSOR_I2C_BurstWrite(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, MS_U32 len)
{
    if (_DrvSensorGetI2CMaster(handle) < 0)
        return -1;

    return I2C_HACKING_I2CWriteRegisterBurst(_DrvSensorGetI2CMaster(handle), cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

MS_S32 DRV_SENSOR_I2C_BurstRead(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, MS_U32 len)
{
    if (_DrvSensorGetI2CMaster(handle) < 0)
        return -1;

    return I2C_HACKING_I2CReadRegisterBurst(_DrvSensorGetI2CMaster(handle), cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

MS_S32 DRV_SENSOR_I2C_ArrayRead(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, MS_U32 len)
{
    u32 i, ret;

    if (_DrvSensorGetI2CMaster(handle) < 0)
        return -1;

    for (i = 0; i < len; i++)
    {
        ret = I2C_HACKING_I2CReadRegisterPair(_DrvSensorGetI2CMaster(handle), cfg->address, pdata[i].reg, &pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }

    return 0;
}

MS_S32 DRV_SENSOR_I2C_Close(struct _i2c_handle_t *handle)
{
    return 0;
}

MS_S32 DRV_SENSOR_I2C_Attach(MS_U32 nCamID, i2c_handle_t *i2c_bus)
{
    MS_S32 ret = 0;

    i2c_bus->nSensorID = nCamID;
    i2c_bus->i2c_open = DRV_SENSOR_I2C_Open;
    i2c_bus->i2c_tx = DRV_SENSOR_I2C_Write;
    i2c_bus->i2c_rx = DRV_SENSOR_I2C_Read;
    i2c_bus->i2c_array_tx = DRV_SENSOR_I2C_ArrayWrite;
    i2c_bus->i2c_array_rx = DRV_SENSOR_I2C_ArrayRead;
    i2c_bus->i2c_burst_tx = DRV_SENSOR_I2C_BurstWrite;
    i2c_bus->i2c_burst_rx = DRV_SENSOR_I2C_BurstRead;
    i2c_bus->i2c_close = DRV_SENSOR_I2C_Close;

    return ret;
}
