#include "cam_os_wrapper.h"
#include "cam_drv_i2c.h"
#include "../../../../../../driver/SensorDriver/drv/pub/sensor_i2c_api.h"

s32 WriteRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 value, ISP_I2C_FMT fmt);
s32 WriteRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, void *value, s32 len, ISP_I2C_FMT fmt);
s32 ReadRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, void *value, s32 len, ISP_I2C_FMT fmt);
s32 ReadRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 *val, ISP_I2C_FMT fmt);

s32 WriteRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 value, ISP_I2C_FMT fmt)
{
    u8 data[4] = {0};
    tI2cHandle tHandle;
    tI2cMsg msg;

    CamI2cOpen(&tHandle, nr);

    switch (fmt)
    {
    case I2C_FMT_A8D8:
        data[0] = reg & 0xff;
        data[1] = value & 0xff;

        msg.addr = slaveAddr >> 1;
        msg.flags = 0;
        msg.buf = data;
        msg.len = 2;
        break;
    case I2C_FMT_A16D8:
        data[0] = (reg >> 8) & 0xff;
        data[1] = reg & 0xff;
        data[2] = value & 0xff;

        msg.addr = slaveAddr >> 1;
        msg.flags = 0;
        msg.buf = data;
        msg.len = 3;
        break;
    case I2C_FMT_A8D16:
        data[0] = reg & 0xff;
        data[1] = (value >> 8) & 0xff;
        data[2] = value & 0xff;

        msg.addr = slaveAddr >> 1;
        msg.flags = 0;
        msg.buf = data;
        msg.len = 3;
        break;
    case I2C_FMT_A16D16:
        data[0] = (reg >> 8) & 0xff;
        data[1] = reg & 0xff;
        data[2] = (value >> 8) & 0xff;
        data[3] = value & 0xff;

        msg.addr = slaveAddr >> 1;
        msg.flags = 0;
        msg.buf = data;
        msg.len = 4;
        break;
    default:
        CamI2cClose(&tHandle);
        return 0;
    }

    if (CamI2cTransfer(&tHandle, &msg, 1) < 0)
    {
        CamI2cClose(&tHandle);
        return -1;
    }

    CamI2cClose(&tHandle);
    return 0;
}
EXPORT_SYMBOL(WriteRegisterPair);

s32 WriteRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, void *value, s32 len, ISP_I2C_FMT fmt)
{
    u8 data[34] = {0};
    tI2cHandle tHandle;
    tI2cMsg msg;
    u32 i;

    if (len > 16)
        return -1;

    CamI2cOpen(&tHandle, nr);

    switch (fmt)
    {
    case I2C_FMT_A8D8:
        data[0] = reg & 0xff;
        for (i = 0; i < len; i++)
            data[i + 1] = ((u8 *)value)[i];

        msg.addr = slaveAddr >> 1;
        msg.flags = 0;
        msg.buf = data;
        msg.len = i + 1;
        break;
    case I2C_FMT_A16D8:
        data[0] = (reg >> 8) & 0xff;
        data[1] = reg & 0xff;
        for (i = 0; i < len; i++)
            data[i + 2] = ((u8 *)value)[i];

        msg.addr = slaveAddr >> 1;
        msg.flags = 0;
        msg.buf = data;
        msg.len = len + 2;
        break;
    case I2C_FMT_A8D16:
        data[0] = reg & 0xff;
        for (i = 0; i < len; i++)
        {
            data[i * 2 + 1] = (((u16 *)value)[i] >> 8) & 0xff;
            data[i * 2 + 2] = ((u16 *)value)[i] & 0xff;
        }

        msg.addr = slaveAddr >> 1;
        msg.flags = 0;
        msg.buf = data;
        msg.len = len * 2 + 1;
        break;
    case I2C_FMT_A16D16:
        data[0] = (reg >> 8) & 0xff;
        data[1] = reg & 0xff;
        for (i = 0; i < len; i++)
        {
            data[i * 2 + 2] = (((u16 *)value)[i] >> 8) & 0xff;
            data[i * 2 + 3] = ((u16 *)value)[i] & 0xff;
        }

        msg.addr = slaveAddr >> 1;
        msg.flags = 0;
        msg.buf = data;
        msg.len = (len + 1) * 2;
        break;
    default:
        CamI2cClose(&tHandle);
        return 0;
    }

    if (CamI2cTransfer(&tHandle, &msg, 1) < 0)
    {
        CamI2cClose(&tHandle);
        return -1;
    }

    CamI2cClose(&tHandle);
    return 0;
}

s32 ReadRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, void *value, s32 len, ISP_I2C_FMT fmt)
{
    u8 aRdReg[2];
    tI2cHandle tHandle;
    tI2cMsg msg[2];

    CamI2cOpen(&tHandle, nr);

    switch (fmt)
    {
    case I2C_FMT_A8D8:
        msg[0].addr = slaveAddr >> 1;
        msg[0].flags = 0;
        msg[0].buf = (u8 *)&reg;
        msg[0].len = 1;

        msg[1].addr = slaveAddr >> 1;
        msg[1].flags = I2C_M_RD;
        msg[1].buf = value;
        msg[1].len = len;
        break;
    case I2C_FMT_A16D8:
        aRdReg[0] = (reg >> 8) & 0xff;
        aRdReg[1] = reg & 0xff;
        msg[0].addr = slaveAddr >> 1;
        msg[0].flags = 0;
        msg[0].buf = aRdReg;
        msg[0].len = 2;

        msg[1].addr = slaveAddr >> 1;
        msg[1].flags = I2C_M_RD;
        msg[1].buf = value;
        msg[1].len = len;
        break;
    default:
        CamI2cClose(&tHandle);
        return 0;
    }

    if (CamI2cTransfer(&tHandle, msg, 2) < 0)
    {
        CamI2cClose(&tHandle);
        return -1;
    }

    CamI2cClose(&tHandle);
    return 0;
}
EXPORT_SYMBOL(ReadRegisterBurst);

s32 ReadRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 *val, ISP_I2C_FMT fmt)
{
    u8 data[4] = {0};
    tI2cHandle tHandle;
    tI2cMsg msg[2];

    CamI2cOpen(&tHandle, nr);

    switch (fmt)
    {
    case I2C_FMT_A8D8:
        data[0] = reg & 0xff;
        msg[0].addr = slaveAddr >> 1;
        msg[0].flags = 0;
        msg[0].buf = data;
        msg[0].len = 1;

        msg[1].addr = slaveAddr >> 1;
        msg[1].flags = I2C_M_RD;
        msg[1].buf = data;
        msg[1].len = 1;
        if (CamI2cTransfer(&tHandle, msg, 2) < 0)
        {
            CamI2cClose(&tHandle);
            return -1;
        }
        *val = data[0];
        break;
    case I2C_FMT_A16D8:
        data[0] = (reg >> 8) & 0xff;
        data[1] = reg & 0xff;
        msg[0].addr = slaveAddr >> 1;
        msg[0].flags = 0;
        msg[0].buf = data;
        msg[0].len = 2;

        msg[1].addr = slaveAddr >> 1;
        msg[1].flags = I2C_M_RD;
        msg[1].buf = data;
        msg[1].len = 1;
        if (CamI2cTransfer(&tHandle, msg, 2) < 0)
        {
            CamI2cClose(&tHandle);
            return -1;
        }
        *val = data[0];
        break;
    case I2C_FMT_A8D16:
        data[0] = reg & 0xff;
        msg[0].addr = slaveAddr >> 1;
        msg[0].flags = 0;
        msg[0].buf = data;
        msg[0].len = 1;

        msg[1].addr = slaveAddr >> 1;
        msg[1].flags = I2C_M_RD;
        msg[1].buf = data;
        msg[1].len = 2;
        if (CamI2cTransfer(&tHandle, msg, 2) < 0)
        {
            CamI2cClose(&tHandle);
            return -1;
        }
        *val = (data[0] << 8) | data[1];
        break;
    case I2C_FMT_A16D16:
        data[0] = (reg >> 8) & 0xff;
        data[1] = reg & 0xff;
        msg[0].addr = slaveAddr >> 1;
        msg[0].flags = 0;
        msg[0].buf = data;
        msg[0].len = 2;

        msg[1].addr = slaveAddr >> 1;
        msg[1].flags = I2C_M_RD;
        msg[1].buf = data;
        msg[1].len = 2;
        if (CamI2cTransfer(&tHandle, msg, 2) < 0)
        {
            CamI2cClose(&tHandle);
            return -1;
        }
        *val = (data[0] << 8) | data[1];
        break;
    default:
        break;
    }

    CamI2cClose(&tHandle);
    return 0;
}
EXPORT_SYMBOL(ReadRegisterPair);
