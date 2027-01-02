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
    u16 uVar1;
    short sVar4;
    void *p0;
    u8 *puVar6;
    u16 *puVar7;
    struct i2c_msg msg;
    u8 data[34];
    u8 uVar3;

    data[0] = 0;
    data[1] = 0;
    memset(data + 2,0,0x20);
    if (len < 0 || len >= 0x11)
        return -1;
    p0 = i2c_get_adapter(nr);
    if (p0 == NULL)
    {
        printk("\0013i2c get adapter fail!\n");
    }
    else
    {
        uVar3 = (u8)(reg >> 8);
        sVar4 = (short)len;
        switch (fmt)
        {
            case I2C_FMT_A8D8:
                data[0] = (reg);
                for (; fmt != len; fmt = fmt + I2C_FMT_A16D8)
                    data[fmt + I2C_FMT_A16D8] = value[fmt];
                msg.len = (short)fmt + 1;
                break;
            case I2C_FMT_A16D8:
                data[1] = (reg);
                data[0] = uVar3;
                puVar7 = value + len;
                puVar6 = data + 2;
                for (; value != puVar7; value = value + 1)
                {
                    *puVar6 = (u8)*value;
                    puVar6 = puVar6 + 1;
                }
                msg.len = sVar4 + 2;
                break;
            case I2C_FMT_A8D16:
                puVar6 = data;
                puVar7 = value + len;
                data[0] = (reg);
                for (; value != puVar7; value = value + 1)
                {
                    uVar1 = *value;
                    puVar6[1] = (u8)(uVar1 >> 8);
                    puVar6 = puVar6 + 2;
                    *puVar6 = uVar1;
                }
                msg.len = sVar4 * 2 + 1;
                break;
            case I2C_FMT_A16D16:
                puVar7 = value + len;
                data[1] = (reg);
                data[0] = uVar3;
                puVar6 = data;
                for (; value != puVar7; value = value + 1)
                {
                    uVar1 = *value;
                    puVar6[3] = uVar1;
                    puVar6[2] = (u8)(uVar1 >> 8);
                    puVar6 = puVar6 + 2;
                }
                msg.len = (sVar4 + 1) * 2;
                break;
            default:
                return 0;
        }
        msg.addr = slaveAddr >> 1;
        msg.buf = data;
        msg.flags = 0;
        if (-1 < i2c_transfer(p0,&msg,1))
            return 0;
        printk("\0013i2c-%d timeout\n", nr);
    }
    return -1;
}

s32 ReadRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, u16 *value, s32 len, ISP_I2C_FMT fmt)
{
    void *p0;
    int iVar2;
    struct i2c_msg msg[2];
    u8 data[512];

    data[0] = 0;
    data[1] = 0;
    data[2] = 0;
    data[3] = 0;
    memset(data + 4,0,0x1fc);
    if (len < 0 || len >= 0x201)
        return -1;
    p0 = i2c_get_adapter(nr);
    if (p0 == NULL)
    {
        printk("\0013i2c get adapter fail!\n");
        return -1;
    }
    if (fmt != I2C_FMT_A8D8)
    {
        for (iVar2 = 0; iVar2 != len; iVar2 = iVar2 + 1)
            value[iVar2] = data[iVar2];
        return 0;
    }
    msg[0].addr = slaveAddr >> 1;
    data[0] = reg;
    msg[0].flags = 0;
    msg[0].len = 1;
    msg[1].flags = 1;
    msg[1].len = (__u16)len;
    msg[0].buf = data;
    msg[1].addr = msg[0].addr;
    msg[1].buf = data;
    if (i2c_transfer(p0,msg,2) >= 0)
    {
        for (iVar2 = 0; iVar2 != len; iVar2 = iVar2 + 1)
            value[iVar2] = data[iVar2];
        return 0;
    }
    printk("\0013i2c-%d timeout\n", nr);
    return -1;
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
