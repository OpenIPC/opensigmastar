#include "../../../../../sensordriver/sensor_i2c_api.h"
#include "../../inc/sensorif_log.h"
#include "../../../hal/infinity6b0/inc/hal_sensor_if.h"
#include "cam_os_wrapper.h"
#include "../../inc/drv_sensor_i2c.h"

int DrvSensorI2COpen0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg);
int DrvSensorI2CWrite0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, short unsigned int reg, short unsigned int data);
int DrvSensorI2CRead0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, short unsigned int reg, volatile short unsigned int *data);
int DrvSensorI2CArrayWrite0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, unsigned int len);
int DrvSensorI2CBurstWrite0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, unsigned int len);
int DrvSensorI2CArrayRead0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, unsigned int len);
int DrvSensorI2CClose0(struct _i2c_handle_t *handle);
int DrvSensorI2COpen1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg);
int DrvSensorI2CWrite1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, short unsigned int reg, short unsigned int data);
int DrvSensorI2CRead1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, short unsigned int reg, volatile short unsigned int *data);
int DrvSensorI2CArrayWrite1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, unsigned int len);
int DrvSensorI2CBurstWrite1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, unsigned int len);
int DrvSensorI2CArrayRead1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, unsigned int len);
int DrvSensorI2CClose1(struct _i2c_handle_t *handle);
int DrvSensorI2COpen2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg);
int DrvSensorI2CWrite2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, short unsigned int reg, short unsigned int data);
int DrvSensorI2CRead2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, short unsigned int reg, volatile short unsigned int *data);
int DrvSensorI2CArrayWrite2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, unsigned int len);
int DrvSensorI2CBurstWrite2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, unsigned int len);
int DrvSensorI2CArrayRead2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, unsigned int len);
int DrvSensorI2CClose2(struct _i2c_handle_t *handle);
int DrvSensorI2CAttach(unsigned int nCamID, i2c_handle_t *i2c_bus);

s32 WriteRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 value, ISP_I2C_FMT fmt);
s32 WriteRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, void *value, s32 len, ISP_I2C_FMT fmt);
s32 ReadRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, void *value, s32 len, ISP_I2C_FMT fmt);
s32 ReadRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 *val, ISP_I2C_FMT fmt);

int DrvSensorI2COpen0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg)
{
    return 0;
}

int DrvSensorI2CWrite0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, short unsigned int reg, short unsigned int data)
{
    return WriteRegisterPair(0, cfg->address, reg, data, cfg->fmt);
}

int DrvSensorI2CRead0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, short unsigned int reg, volatile short unsigned int *data)
{
    return ReadRegisterPair(0, cfg->address, reg, (u16 *)data, cfg->fmt);
}

int DrvSensorI2CArrayWrite0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, unsigned int len)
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

int DrvSensorI2CBurstWrite0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, unsigned int len)
{
    return WriteRegisterBurst(0, cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

int DrvSensorI2CArrayRead0(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, unsigned int len)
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

int DrvSensorI2CClose0(struct _i2c_handle_t *handle)
{
    return 0;
}

int DrvSensorI2COpen1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg)
{
    return 0;
}

int DrvSensorI2CWrite1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, short unsigned int reg, short unsigned int data)
{
    return WriteRegisterPair(1, cfg->address, reg, data, cfg->fmt);
}

int DrvSensorI2CRead1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, short unsigned int reg, volatile short unsigned int *data)
{
    return ReadRegisterPair(1, cfg->address, reg, (u16 *)data, cfg->fmt);
}

int DrvSensorI2CArrayWrite1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, unsigned int len)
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

int DrvSensorI2CBurstWrite1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, unsigned int len)
{
    return WriteRegisterBurst(1, cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

int DrvSensorI2CArrayRead1(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, unsigned int len)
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

int DrvSensorI2CClose1(struct _i2c_handle_t *handle)
{
    return 0;
}

int DrvSensorI2COpen2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg)
{
    return 0;
}

int DrvSensorI2CWrite2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, short unsigned int reg, short unsigned int data)
{
    return WriteRegisterPair(2, cfg->address, reg, data, cfg->fmt);
}

int DrvSensorI2CRead2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, short unsigned int reg, volatile short unsigned int *data)
{
    return ReadRegisterPair(2, cfg->address, reg, (u16 *)data, cfg->fmt);
}

int DrvSensorI2CArrayWrite2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, unsigned int len)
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

int DrvSensorI2CBurstWrite2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, unsigned int len)
{
    return WriteRegisterBurst(2, cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

int DrvSensorI2CArrayRead2(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, unsigned int len)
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

int DrvSensorI2CClose2(struct _i2c_handle_t *handle)
{
    return 0;
}

int DrvSensorI2CAttach(unsigned int nCamID, i2c_handle_t *i2c_bus)
{
    s32 sVar1;
    void *pcVar3;

    sVar1 = HalSensorGetI2CMaster(nCamID);
    if (sVar1 != 1)
    {
        if (sVar1 != 2)
        {
            if (sVar1 != 0)
            {
                i2c_bus->i2c_open = NULL;
                i2c_bus->i2c_tx = NULL;
                i2c_bus->i2c_rx = NULL;
                i2c_bus->i2c_array_tx = NULL;
                i2c_bus->i2c_array_rx = NULL;
                i2c_bus->i2c_close = NULL;
                SNRIF_DMSG(SNRIF_LOG_ERR, "[%s] err not support function\n",__FUNCTION__);
                return -2;
            }
            i2c_bus->nSensorID = nCamID;
            i2c_bus->i2c_open = DrvSensorI2COpen0;
            i2c_bus->i2c_tx = DrvSensorI2CWrite0;
            i2c_bus->i2c_rx = DrvSensorI2CRead0;
            i2c_bus->i2c_array_tx = DrvSensorI2CArrayWrite0;
            i2c_bus->i2c_burst_tx = DrvSensorI2CBurstWrite0;
            i2c_bus->i2c_array_rx = DrvSensorI2CArrayRead0;
            i2c_bus->i2c_close = DrvSensorI2CClose0;
            return 0;
        }
        i2c_bus->i2c_open = DrvSensorI2COpen2;
        i2c_bus->i2c_tx = DrvSensorI2CWrite2;
        i2c_bus->i2c_rx = DrvSensorI2CRead2;
        i2c_bus->i2c_array_tx = DrvSensorI2CArrayWrite2;
        i2c_bus->i2c_burst_tx = DrvSensorI2CBurstWrite2;
        i2c_bus->i2c_array_rx = DrvSensorI2CArrayRead2;
        pcVar3 = DrvSensorI2CClose2;
    }
    else
    {
        i2c_bus->i2c_open = DrvSensorI2COpen1;
        i2c_bus->i2c_tx = DrvSensorI2CWrite1;
        i2c_bus->i2c_rx = DrvSensorI2CRead1;
        i2c_bus->i2c_array_tx = DrvSensorI2CArrayWrite1;
        i2c_bus->i2c_burst_tx = DrvSensorI2CBurstWrite1;
        i2c_bus->i2c_array_rx = DrvSensorI2CArrayRead1;
        pcVar3 = DrvSensorI2CClose1;
    }
    i2c_bus->i2c_close = pcVar3;
    i2c_bus->nSensorID = nCamID;
    return 0;
}
