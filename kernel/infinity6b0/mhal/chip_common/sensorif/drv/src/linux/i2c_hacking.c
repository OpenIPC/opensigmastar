#include <linux/i2c.h>
#include "../../../../../sensordriver/sensor_i2c_api.h"

s32 WriteRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 value, ISP_I2C_FMT fmt);
s32 WriteRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, u16 *value, s32 len, ISP_I2C_FMT fmt);
s32 ReadRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, u16 *value, s32 len, ISP_I2C_FMT fmt);
s32 ReadRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 *val, ISP_I2C_FMT fmt);

s32 WriteRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 value, ISP_I2C_FMT fmt)
{
    void *p0;
    u8 data[4];
    struct i2c_msg msg;
    u8 uVar3;
    u8 uVar4;

    msg.buf = (__u8 *)(u32)value;
    *(u32 *)((char *)&msg + 4) = (reg);
    *(u32 *)&msg = (slaveAddr);
    data[0] = 0;
    data[1] = 0;
    data[2] = 0;
    data[3] = 0;
    p0 = i2c_get_adapter(nr);
    if (p0 == NULL)
    {
        printk("\0013i2c get adapter fail!\n");
        return -1;
    }
    uVar3 = (u8)(value >> 8);
    uVar4 = (u8)(reg >> 8);
    switch (fmt)
    {
        case I2C_FMT_A8D8:
            msg.len = 2;
            data[1] = (value);
            data[0] = (reg);
            break;
        case I2C_FMT_A16D8:
            data[1] = (reg);
            data[0] = uVar4;
            goto LAB_00034f4e;
        case I2C_FMT_A8D16:
            data[1] = uVar3;
            data[0] = (reg);
        LAB_00034f4e:
            msg.len = 3;
            data[2] = (value);
            break;
        case I2C_FMT_A16D16:
            data[1] = (reg);
            data[0] = uVar4;
            data[2] = uVar3;
            data[3] = (value);
            msg.len = 4;
            break;
        default:
            return 0;
    }
    msg.flags = 0;
    msg.addr = slaveAddr >> 1;
    msg.buf = data;
    if (i2c_transfer(p0,&msg,1) < 0)
    {
        printk("\0013i2c-%d timeout\n", nr);
        return -1;
    }
    return 0;
}
EXPORT_SYMBOL(WriteRegisterPair);

s32 WriteRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, u16 *value, s32 len, ISP_I2C_FMT fmt)
{
    u8 data[34] = {0};
    struct i2c_adapter *adap;
    struct i2c_msg msg;
    unsigned int i;
    if (len > 16)
        return -1;
    adap = i2c_get_adapter(nr);
    if (adap == NULL)
    {
        printk(KERN_ERR "i2c get adapter fail!\n");
        return -1;
    }
    switch (fmt)
    {
        case I2C_FMT_A8D8:
            data[0] = reg & 0xff;
            for (i = 0; i < len; i++)
                data[i + 1] = value[i] & 0xff;
            msg.len = i + 1;
            break;
        case I2C_FMT_A16D8:
            data[0] = reg >> 8;
            data[1] = reg & 0xff;
            for (i = 0; i < len; i++)
                data[i + 2] = value[i] & 0xff;
            msg.len = i + 2;
            break;
        case I2C_FMT_A8D16:
            data[0] = reg & 0xff;
            for (i = 0; i < len; i++)
            {
                data[i * 2 + 1] = value[i] >> 8;
                data[i * 2 + 2] = value[i] & 0xff;
            }
            msg.len = i * 2 + 1;
            break;
        case I2C_FMT_A16D16:
            data[0] = reg >> 8;
            data[1] = reg & 0xff;
            for (i = 0; i < len; i++)
            {
                data[i * 2 + 2] = value[i] >> 8;
                data[i * 2 + 3] = value[i] & 0xff;
            }
            msg.len = (i + 1) * 2;
            break;
        default:
            return 0;
    }
    msg.addr = slaveAddr >> 1;
    msg.flags = 0;
    msg.buf = data;
    if (i2c_transfer(adap, &msg, 1) < 0)
    {
        printk(KERN_ERR "i2c-%d timeout\n", nr);
        return -1;
    }
    return 0;
}

s32 ReadRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, u16 *value, s32 len, ISP_I2C_FMT fmt)
{
    struct i2c_adapter *adpa;
    u8 data[512] = {0};
    u32 i;

    if (len > 512)
        return -1;
    adpa = i2c_get_adapter(nr);
    if (!adpa)
    {
        printk(KERN_ERR "i2c get adapter fail!\n");
        return -1;
    }
    switch (fmt)
    {
        case I2C_FMT_A8D8:
        {
            struct i2c_msg msg[2] = {{.addr = slaveAddr >> 1, .flags = 0, .buf = data, .len = 1}, {.addr = slaveAddr >> 1, .flags = I2C_M_RD, .buf = data, .len = len}};

            data[0] = reg & 0xff;
            if (i2c_transfer(adpa, msg, 2) < 0)
            {
                printk(KERN_ERR "i2c-%d timeout\n", nr);
                return -1;
            }
            break;
        }
        default:
            break;
    }
    for (i = 0; i < len; i++)
        value[i] = data[i];
    return 0;
}
EXPORT_SYMBOL(ReadRegisterBurst);

s32 ReadRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 *val, ISP_I2C_FMT fmt)
{
    u8 data[4] = {0};
    struct i2c_adapter *adap;
    struct i2c_msg msg[2];

    adap = i2c_get_adapter(nr);
    if (!adap)
    {
        printk(KERN_ERR "i2c get adapter fail!\n");
        return -1;
    }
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
            break;
        default:
            return 0;
    }
    if (i2c_transfer(adap, msg, 2) < 0)
    {
        printk(KERN_ERR "i2c-%d timeout\n", nr);
        return -1;
    }
    if (fmt == I2C_FMT_A8D8 || fmt == I2C_FMT_A16D8)
    {
        *val = data[0];
    }
    else
        *val = (data[0] << 8) | data[1];
    return 0;
}
EXPORT_SYMBOL(ReadRegisterPair);
