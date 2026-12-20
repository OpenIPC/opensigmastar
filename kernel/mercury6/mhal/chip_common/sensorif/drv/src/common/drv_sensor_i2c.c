#include "cam_os_wrapper.h"
#include "../../inc/sensorif_log.h"
#include "../../../hal/mercury6/inc/hal_sensor_if.h"
#include "../../inc/drv_sensor_i2c.h"

s32 WriteRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 value, ISP_I2C_FMT fmt);
s32 WriteRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, void *value, s32 len, ISP_I2C_FMT fmt);
s32 ReadRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, void *value, s32 len, ISP_I2C_FMT fmt);
s32 ReadRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 *val, ISP_I2C_FMT fmt);

inline s32 DrvSensorI2COpen0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg)
{
    return 0;
}

s32 DrvSensorI2CWrite0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, u16 reg, u16 data)
{
    return WriteRegisterPair(0, cfg->address, reg, data, cfg->fmt);
}

s32 DrvSensorI2CRead0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, u16 reg, volatile u16 *data)
{
    return ReadRegisterPair(0, cfg->address, reg, (u16 *)data, cfg->fmt);
}

s32 DrvSensorI2CArrayWrite0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, u32 len)
{
    u32 i;
    u32 ret;

    for (i = 0; i < len; i++)
    {
        ret = WriteRegisterPair(0, cfg->address, pdata[i].reg, pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }
    return 0;
}

s32 DrvSensorI2CBurstWrite0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, u32 len)
{
    return WriteRegisterBurst(0, cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

s32 DrvSensorI2CBurstRead0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, u32 len)
{
    return ReadRegisterBurst(0, cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

s32 DrvSensorI2CArrayRead0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, u32 len)
{
    u32 i;
    u32 ret;

    for (i = 0; i < len; i++)
    {
        ret = ReadRegisterPair(0, cfg->address, pdata[i].reg, &pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }
    return 0;
}

inline s32 DrvSensorI2CClose0(struct _i2c_handle_t *handle)
{
    return 0;
}

s32 DrvSensorI2COpen1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg)
{
    return 0;
}

s32 DrvSensorI2CWrite1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, u16 reg, u16 data)
{
    return WriteRegisterPair(1, cfg->address, reg, data, cfg->fmt);
}

s32 DrvSensorI2CRead1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, u16 reg, volatile u16 *data)
{
    return ReadRegisterPair(1, cfg->address, reg, (u16 *)data, cfg->fmt);
}

s32 DrvSensorI2CArrayWrite1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, u32 len)
{
    u32 i;
    u32 ret;

    for (i = 0; i < len; i++)
    {
        ret = WriteRegisterPair(1, cfg->address, pdata[i].reg, pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }
    return 0;
}

s32 DrvSensorI2CBurstWrite1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, u32 len)
{
    return WriteRegisterBurst(1, cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

s32 DrvSensorI2CBurstRead1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, u32 len)
{
    return ReadRegisterBurst(1, cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

s32 DrvSensorI2CArrayRead1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, u32 len)
{
    u32 i;
    u32 ret;

    for (i = 0; i < len; i++)
    {
        ret = ReadRegisterPair(1, cfg->address, pdata[i].reg, &pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }
    return 0;
}

s32 DrvSensorI2CClose1(struct _i2c_handle_t *handle)
{
    return 0;
}

s32 DrvSensorI2COpen2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg)
{
    return 0;
}

s32 DrvSensorI2CWrite2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, u16 reg, u16 data)
{
    return WriteRegisterPair(2, cfg->address, reg, data, cfg->fmt);
}

s32 DrvSensorI2CRead2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, u16 reg, volatile u16 *data)
{
    return ReadRegisterPair(2, cfg->address, reg, (u16 *)data, cfg->fmt);
}

s32 DrvSensorI2CArrayWrite2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, u32 len)
{
    u32 i;
    u32 ret;

    for (i = 0; i < len; i++)
    {
        ret = WriteRegisterPair(2, cfg->address, pdata[i].reg, pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }
    return 0;
}

s32 DrvSensorI2CBurstWrite2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, u32 len)
{
    return WriteRegisterBurst(2, cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

s32 DrvSensorI2CBurstRead2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, u32 len)
{
    return ReadRegisterBurst(2, cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

s32 DrvSensorI2CArrayRead2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, u32 len)
{
    u32 i;
    u32 ret;

    for (i = 0; i < len; i++)
    {
        ret = ReadRegisterPair(2, cfg->address, pdata[i].reg, &pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }
    return 0;
}

s32 DrvSensorI2CClose2(struct _i2c_handle_t *handle)
{
    return 0;
}

s32 DrvSensorI2COpen3(struct _i2c_handle_t *handle, app_i2c_cfg *cfg)
{
    return 0;
}

s32 DrvSensorI2CWrite3(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, u16 reg, u16 data)
{
    return WriteRegisterPair(3, cfg->address, reg, data, cfg->fmt);
}

s32 DrvSensorI2CRead3(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, u16 reg, volatile u16 *data)
{
    return ReadRegisterPair(3, cfg->address, reg, (u16 *)data, cfg->fmt);
}

s32 DrvSensorI2CArrayWrite3(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, u32 len)
{
    u32 i;
    u32 ret;

    for (i = 0; i < len; i++)
    {
        ret = WriteRegisterPair(3, cfg->address, pdata[i].reg, pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }
    return 0;
}

s32 DrvSensorI2CBurstWrite3(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, u32 len)
{
    return WriteRegisterBurst(3, cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

s32 DrvSensorI2CBurstRead3(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, u32 len)
{
    return ReadRegisterBurst(3, cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

s32 DrvSensorI2CArrayRead3(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, u32 len)
{
    u32 i;
    u32 ret;

    for (i = 0; i < len; i++)
    {
        ret = ReadRegisterPair(3, cfg->address, pdata[i].reg, &pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }
    return 0;
}

s32 DrvSensorI2CClose3(struct _i2c_handle_t *handle)
{
    return 0;
}

s32 DrvSensorI2CAttach(u32 nCamID, i2c_handle_t *i2c_bus)
{
    u32 nI2CMaster;
    s32 ret = 0;

    nI2CMaster = HalSensorGetI2CMaster(nCamID);

    switch (nI2CMaster)
    {
    case 0:
        i2c_bus->i2c_open = DrvSensorI2COpen0;
        i2c_bus->i2c_tx = DrvSensorI2CWrite0;
        i2c_bus->i2c_rx = DrvSensorI2CRead0;
        i2c_bus->i2c_array_tx = DrvSensorI2CArrayWrite0;
        i2c_bus->i2c_array_rx = DrvSensorI2CArrayRead0;
        i2c_bus->i2c_burst_tx = DrvSensorI2CBurstWrite0;
        i2c_bus->i2c_burst_rx = DrvSensorI2CBurstRead0;
        i2c_bus->i2c_close = DrvSensorI2CClose0;
        i2c_bus->nSensorID = nCamID;
        break;
    case 1:
        i2c_bus->i2c_open = DrvSensorI2COpen1;
        i2c_bus->i2c_tx = DrvSensorI2CWrite1;
        i2c_bus->i2c_rx = DrvSensorI2CRead1;
        i2c_bus->i2c_array_tx = DrvSensorI2CArrayWrite1;
        i2c_bus->i2c_array_rx = DrvSensorI2CArrayRead1;
        i2c_bus->i2c_burst_tx = DrvSensorI2CBurstWrite1;
        i2c_bus->i2c_burst_rx = DrvSensorI2CBurstRead1;
        i2c_bus->i2c_close = DrvSensorI2CClose1;
        i2c_bus->nSensorID = nCamID;
        break;
    case 2:
        i2c_bus->i2c_open = DrvSensorI2COpen2;
        i2c_bus->i2c_tx = DrvSensorI2CWrite2;
        i2c_bus->i2c_rx = DrvSensorI2CRead2;
        i2c_bus->i2c_array_tx = DrvSensorI2CArrayWrite2;
        i2c_bus->i2c_array_rx = DrvSensorI2CArrayRead2;
        i2c_bus->i2c_burst_tx = DrvSensorI2CBurstWrite2;
        i2c_bus->i2c_burst_rx = DrvSensorI2CBurstRead2;
        i2c_bus->i2c_close = DrvSensorI2CClose2;
        i2c_bus->nSensorID = nCamID;
        break;
    case 3:
        i2c_bus->i2c_open = DrvSensorI2COpen3;
        i2c_bus->i2c_tx = DrvSensorI2CWrite3;
        i2c_bus->i2c_rx = DrvSensorI2CRead3;
        i2c_bus->i2c_array_tx = DrvSensorI2CArrayWrite3;
        i2c_bus->i2c_array_rx = DrvSensorI2CArrayRead3;
        i2c_bus->i2c_burst_tx = DrvSensorI2CBurstWrite3;
        i2c_bus->i2c_burst_rx = DrvSensorI2CBurstRead3;
        i2c_bus->i2c_close = DrvSensorI2CClose3;
        i2c_bus->nSensorID = nCamID;
        break;
    default:
        i2c_bus->i2c_open = NULL;
        i2c_bus->i2c_tx = NULL;
        i2c_bus->i2c_rx = NULL;
        i2c_bus->i2c_array_tx = NULL;
        i2c_bus->i2c_array_rx = NULL;
        i2c_bus->i2c_close = NULL;
        SNRIF_DMSG(SNRIF_LOG_ERR, "[%s] err not support function\n", __FUNCTION__);
        ret = -2;
        break;
    }

    return ret;
}
