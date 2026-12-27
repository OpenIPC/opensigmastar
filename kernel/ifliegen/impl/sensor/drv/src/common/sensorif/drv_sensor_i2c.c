#include "cam_os_wrapper.h"
#include "sensor_i2c_api.h"
#include "drv_ss_cus_sensor.h"
#include "hal_sensor_if_pub.h"
#include "drv_sensor_i2c.h"
#include "i2c_hacking.h"
#include "sensor_macros.h"

static u32 _DRV_SENSOR_GetLaneNum(ss_cus_sensor *pSensor)
{
    if (pSensor->sif_bus == CUS_SENIF_BUS_MIPI)
        return pSensor->interface_attr.attr_mipi.mipi_lane_num;
    else if (pSensor->sif_bus == CUS_SENIF_BUS_LVDS)
        return pSensor->interface_attr.attr_lvds.lvds_lane_num;
    else
        return 1;
}

static s32 _DRV_SENSOR_GetI2CMaster(struct _i2c_handle_t *handle)
{
    ss_cus_sensor *pSensor = (ss_cus_sensor *)handle->pdata;

    return HAL_SENSOR_GetI2CMaster(handle->nSensorID, pSensor->sif_bus, _DRV_SENSOR_GetLaneNum(pSensor));
}

MS_S32 DRV_SENSOR_I2COpen(struct _i2c_handle_t *handle, app_i2c_cfg *cfg)
{
    return 0;
}

MS_S32 DRV_SENSOR_I2CWrite(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, MS_U16 reg, MS_U16 data)
{
    if (_DRV_SENSOR_GetI2CMaster(handle) < 0)
        return -1;

    return I2C_HACKING_I2CWriteRegisterPair(_DRV_SENSOR_GetI2CMaster(handle), cfg->address, cfg->speed, reg, data, cfg->fmt);
}

MS_S32 DRV_SENSOR_I2CRead(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, MS_U16 reg, volatile MS_U16 *data)
{
    if (_DRV_SENSOR_GetI2CMaster(handle) < 0)
        return -1;

    return I2C_HACKING_I2CReadRegisterPair(_DRV_SENSOR_GetI2CMaster(handle), cfg->address, cfg->speed, reg, (u16 *)data, cfg->fmt);
}

MS_S32 DRV_SENSOR_I2CArrayWrite(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, MS_U32 len)
{
    MS_U32 i, ret;

    if (_DRV_SENSOR_GetI2CMaster(handle) < 0)
        return -1;

    for (i = 0; i < len; i++)
    {
        ret = I2C_HACKING_I2CWriteRegisterPair(_DRV_SENSOR_GetI2CMaster(handle), cfg->address, cfg->speed, pdata[i].reg, pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }

    return 0;
}

MS_S32 DRV_SENSOR_I2CBurstWrite(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, MS_U32 len)
{
    if (_DRV_SENSOR_GetI2CMaster(handle) < 0)
        return -1;

    return I2C_HACKING_I2CWriteRegisterBurst(_DRV_SENSOR_GetI2CMaster(handle), cfg->address, cfg->speed, pdata->reg, pdata->data, len, cfg->fmt);
}

MS_S32 DRV_SENSOR_I2CBurstRead(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, MS_U32 len)
{
    if (_DRV_SENSOR_GetI2CMaster(handle) < 0)
        return -1;

    return I2C_HACKING_I2CReadRegisterBurst(_DRV_SENSOR_GetI2CMaster(handle), cfg->address, cfg->speed, pdata->reg, pdata->data, len, cfg->fmt);
}

MS_S32 DRV_SENSOR_I2CArrayRead(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, MS_U32 len)
{
    u32 i, ret;

    if (_DRV_SENSOR_GetI2CMaster(handle) < 0)
        return -1;

    for (i = 0; i < len; i++)
    {
        ret = I2C_HACKING_I2CReadRegisterPair(_DRV_SENSOR_GetI2CMaster(handle), cfg->address, cfg->speed, pdata[i].reg, &pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }

    return 0;
}

MS_S32 DRV_SENSOR_I2CClose(struct _i2c_handle_t *handle)
{
    return 0;
}

MS_S32 DRV_SENSOR_I2CAttach(MS_U32 nCamID, i2c_handle_t *i2c_bus)
{
    MS_S32 ret = 0;

    i2c_bus->nSensorID = nCamID;
    i2c_bus->i2c_open = DRV_SENSOR_I2COpen;
    i2c_bus->i2c_tx = DRV_SENSOR_I2CWrite;
    i2c_bus->i2c_rx = DRV_SENSOR_I2CRead;
    i2c_bus->i2c_array_tx = DRV_SENSOR_I2CArrayWrite;
    i2c_bus->i2c_array_rx = DRV_SENSOR_I2CArrayRead;
    i2c_bus->i2c_burst_tx = DRV_SENSOR_I2CBurstWrite;
    i2c_bus->i2c_burst_rx = DRV_SENSOR_I2CBurstRead;
    i2c_bus->i2c_close = DRV_SENSOR_I2CClose;

    return ret;
}
