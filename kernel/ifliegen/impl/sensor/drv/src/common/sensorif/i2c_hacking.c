#include "cam_os_wrapper.h"
#include "sensor_i2c_api.h"
#include "i2c_hacking.h"
#include "drv_iic.h"
#include "sensorif_log.h"
#include "sensor_macros.h"

MS_S32 I2C_HACKING_I2CWriteRegisterPair(s32 nr, u16 slaveAddr, u32 speed, u16 reg, u16 value, ISP_I2C_FMT fmt)
{
    i2c_handle tHandle;
    u8 data[4] = {0};

    if (nr < 0)
        return -1;

    drv_i2c_open(&tHandle, nr);
    drv_i2c_set_clk(&tHandle, speed);

    switch (fmt)
    {
    case I2C_FMT_A8D8:
    {
        struct iic_msg msg;

        data[0] = reg & 0xff;
        data[1] = value & 0xff;

        msg.addr = slaveAddr >> 1;
        msg.flags = 0;
        msg.buf = data;
        msg.len = 2;
        if (drv_i2c_transfer(&tHandle, &msg, 1) < 0)
        {
            drv_i2c_close(&tHandle);
            return -1;
        }
        break;
    }
    case I2C_FMT_A16D8:
    {
        struct iic_msg msg;

        data[0] = (reg >> 8) & 0xff;
        data[1] = reg & 0xff;
        data[2] = value & 0xff;

        msg.addr = slaveAddr >> 1;
        msg.flags = 0;
        msg.buf = data;
        msg.len = 3;
        if (drv_i2c_transfer(&tHandle, &msg, 1) < 0)
        {
            drv_i2c_close(&tHandle);
            return -1;
        }
        break;
    }
    case I2C_FMT_A8D16:
    {
        struct iic_msg msg;

        data[0] = reg & 0xff;
        data[1] = (value >> 8) & 0xff;
        data[2] = value & 0xff;

        msg.addr = slaveAddr >> 1;
        msg.flags = 0;
        msg.buf = data;
        msg.len = 3;
        if (drv_i2c_transfer(&tHandle, &msg, 1) < 0)
        {
            drv_i2c_close(&tHandle);
            return -1;
        }
        break;
    }
    case I2C_FMT_A16D16:
    {
        struct iic_msg msg;

        data[0] = (reg >> 8) & 0xff;
        data[1] = reg & 0xff;
        data[2] = (value >> 8) & 0xff;
        data[3] = value & 0xff;

        msg.addr = slaveAddr >> 1;
        msg.flags = 0;
        msg.buf = data;
        msg.len = 4;
        if (drv_i2c_transfer(&tHandle, &msg, 1) < 0)
        {
            drv_i2c_close(&tHandle);
            return -1;
        }
        break;
    }
    default:
        break;
    }

    drv_i2c_close(&tHandle);
    return 0;
}

MS_S32 I2C_HACKING_I2CWriteRegisterBurst(s32 nr, u16 slaveAddr, u32 speed, u16 reg, void *value, s32 len, ISP_I2C_FMT fmt)
{
    i2c_handle tHandle;
    u8 data[34] = {0};
    u32 i;

    if (len < 0 || len > 16 || nr < 0)
        return -1;

    drv_i2c_open(&tHandle, nr);
    drv_i2c_set_clk(&tHandle, speed);

    switch (fmt)
    {
    case I2C_FMT_A8D8:
    {
        struct iic_msg msg;
        u8 *pDataHolder = (u8 *)value;

        data[0] = reg & 0xff;
        for (i = 0; i < len; i++)
            data[i + 1] = pDataHolder[i];

        msg.addr = slaveAddr >> 1;
        msg.flags = I2C_M_NOSTART;
        msg.buf = data;
        msg.len = i + 1;
        if (drv_i2c_transfer(&tHandle, &msg, 1) < 0)
        {
            drv_i2c_close(&tHandle);
            return -1;
        }
        break;
    }
    case I2C_FMT_A16D8:
    {
        struct iic_msg msg;
        u8 *pDataHolder = (u8 *)value;

        data[0] = (reg >> 8) & 0xff;
        data[1] = reg & 0xff;
        for (i = 0; i < len; i++)
            data[i + 2] = pDataHolder[i];

        msg.addr = slaveAddr >> 1;
        msg.flags = I2C_M_NOSTART;
        msg.buf = data;
        msg.len = len + 2;
        if (drv_i2c_transfer(&tHandle, &msg, 1) < 0)
        {
            drv_i2c_close(&tHandle);
            return -1;
        }
        break;
    }
    case I2C_FMT_A8D16:
    {
        struct iic_msg msg;
        u16 *pDataHolder = (u16 *)value;

        data[0] = reg & 0xff;
        for (i = 0; i < len; i++)
        {
            data[i * 2 + 1] = (pDataHolder[i] >> 8) & 0xff;
            data[i * 2 + 2] = pDataHolder[i] & 0xff;
        }

        msg.addr = slaveAddr >> 1;
        msg.flags = I2C_M_NOSTART;
        msg.buf = data;
        msg.len = len * 2 + 1;
        if (drv_i2c_transfer(&tHandle, &msg, 1) < 0)
        {
            drv_i2c_close(&tHandle);
            return -1;
        }
        break;
    }
    case I2C_FMT_A16D16:
    {
        struct iic_msg msg;
        u16 *pDataHolder = (u16 *)value;

        data[0] = (reg >> 8) & 0xff;
        data[1] = reg & 0xff;
        for (i = 0; i < len; i++)
        {
            data[i * 2 + 2] = (pDataHolder[i] >> 8) & 0xff;
            data[i * 2 + 3] = pDataHolder[i] & 0xff;
        }

        msg.addr = slaveAddr >> 1;
        msg.flags = I2C_M_NOSTART;
        msg.buf = data;
        msg.len = (len + 1) * 2;
        if (drv_i2c_transfer(&tHandle, &msg, 1) < 0)
        {
            drv_i2c_close(&tHandle);
            return -1;
        }
        break;
    }
    default:
        break;
    }

    drv_i2c_close(&tHandle);
    return 0;
}

MS_S32 I2C_HACKING_I2CReadRegisterBurst(s32 nr, u16 slaveAddr, u32 speed, u16 reg, void *value, u32 len, ISP_I2C_FMT fmt)
{
    i2c_handle tHandle;

    if (nr < 0)
        return -1;

    drv_i2c_open(&tHandle, nr);
    drv_i2c_set_clk(&tHandle, speed);

    switch (fmt)
    {
    case I2C_FMT_A8D8:
    {
        struct iic_msg msg[2];

        msg[0].addr = slaveAddr >> 1;
        msg[0].flags = 0;
        msg[0].buf = (u8 *)&reg;
        msg[0].len = 1;

        msg[1].addr = slaveAddr >> 1;
        msg[1].flags = I2C_M_RD | I2C_M_NOSTART;
        msg[1].buf = value;
        msg[1].len = len;
        if (drv_i2c_transfer(&tHandle, msg, 2) < 0)
        {
            drv_i2c_close(&tHandle);
            return -1;
        }
        break;
    }
    case I2C_FMT_A16D8:
    {
        struct iic_msg msg[2];
        u8 aRdReg[2];

        aRdReg[0] = (reg >> 8) & 0xff;
        aRdReg[1] = reg & 0xff;
        msg[0].addr = slaveAddr >> 1;
        msg[0].flags = 0;
        msg[0].buf = aRdReg;
        msg[0].len = 2;

        msg[1].addr = slaveAddr >> 1;
        msg[1].flags = I2C_M_RD | I2C_M_NOSTART;
        msg[1].buf = value;
        msg[1].len = len;
        if (drv_i2c_transfer(&tHandle, msg, 2) < 0)
        {
            drv_i2c_close(&tHandle);
            return -1;
        }
        break;
    }
    default:
        SNR_LOG(SNR_LOG_ERR, "burst read of 16 bit registers is not supported\n");
        drv_i2c_close(&tHandle);
        return -1;
    }

    drv_i2c_close(&tHandle);
    return 0;
}

MS_S32 I2C_HACKING_I2CReadRegisterPair(s32 nr, u16 slaveAddr, u32 speed, u16 reg, u16 *val, ISP_I2C_FMT fmt)
{
    i2c_handle tHandle;
    u8 data[4] = {0};

    if (nr < 0)
        return -1;

    drv_i2c_open(&tHandle, nr);
    drv_i2c_set_clk(&tHandle, speed);

    switch (fmt)
    {
    case I2C_FMT_A8D8:
    {
        struct iic_msg msg[2];

        data[0] = reg & 0xff;
        msg[0].addr = slaveAddr >> 1;
        msg[0].flags = 0;
        msg[0].buf = data;
        msg[0].len = 1;

        msg[1].addr = slaveAddr >> 1;
        msg[1].flags = I2C_M_RD;
        msg[1].buf = data;
        msg[1].len = 1;
        if (drv_i2c_transfer(&tHandle, msg, 2) < 0)
        {
            drv_i2c_close(&tHandle);
            return -1;
        }
        *val = data[0];
        break;
    }
    case I2C_FMT_A16D8:
    {
        struct iic_msg msg[2];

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
        if (drv_i2c_transfer(&tHandle, msg, 2) < 0)
        {
            drv_i2c_close(&tHandle);
            return -1;
        }
        *val = data[0];
        break;
    }
    case I2C_FMT_A8D16:
    {
        struct iic_msg msg[2];

        data[0] = reg & 0xff;
        msg[0].addr = slaveAddr >> 1;
        msg[0].flags = 0;
        msg[0].buf = data;
        msg[0].len = 1;

        msg[1].addr = slaveAddr >> 1;
        msg[1].flags = I2C_M_RD;
        msg[1].buf = data;
        msg[1].len = 2;
        if (drv_i2c_transfer(&tHandle, msg, 2) < 0)
        {
            drv_i2c_close(&tHandle);
            return -1;
        }
        *val = (data[0] << 8) | data[1];
        break;
    }
    case I2C_FMT_A16D16:
    {
        struct iic_msg msg[2];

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
        if (drv_i2c_transfer(&tHandle, msg, 2) < 0)
        {
            drv_i2c_close(&tHandle);
            return -1;
        }
        *val = (data[0] << 8) | data[1];
        break;
    }
    default:
        break;
    }

    drv_i2c_close(&tHandle);
    return 0;
}
