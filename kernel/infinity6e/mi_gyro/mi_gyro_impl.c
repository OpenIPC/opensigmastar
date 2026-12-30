#include <linux/gpio.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/sched.h>
#include <linux/string.h>
#include <linux/wait.h>

#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_gyro_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "sensor_i2c_api.h"
#include "mi_gyro_impl.h"

#define GYRO_DEV_NUM  1
#define GYRO_INT_GPIO 10

enum _GYROSENSOR_ICG20660_REG
{
    GSEN_ICG20660_SELF_TEST_X_GYRO = 0,
    GSEN_ICG20660_SELF_TEST_Y_GYRO = 1,
    GSEN_ICG20660_SELF_TEST_Z_GYRO = 2,
    GSEN_ICG20660_XG_OFFS_TC_H = 4,
    GSEN_ICG20660_XG_OFFS_TC_L = 5,
    GSEN_ICG20660_YG_OFFS_TC_H = 6,
    GSEN_ICG20660_YG_OFFS_TC_L = 7,
    GSEN_ICG20660_ZG_OFFS_TC_H = 8,
    GSEN_ICG20660_ZG_OFFS_TC_L = 9,
    GSEN_ICG20660_XG_OFFS_USRH = 19,
    GSEN_ICG20660_XG_OFFS_USRL = 20,
    GSEN_ICG20660_YG_OFFS_USRH = 21,
    GSEN_ICG20660_YG_OFFS_USRL = 22,
    GSEN_ICG20660_ZG_OFFS_USRH = 23,
    GSEN_ICG20660_ZG_OFFS_USRL = 24,
    GSEN_ICG20660_SMPLRT_DIV = 25,
    GSEN_ICG20660_CONFIG = 26,
    GSEN_ICG20660_GYRO_CONFIG = 27,
    GSEN_ICG20660_ACCEL_CONFIG = 28,
    GSEN_ICG20660_ACCEL_CONFIG2 = 29,
    GSEN_ICG20660_FIFO_EN = 35,
    GSEN_ICG20660_FSYNC_INT_STATUS = 54,
    GSEN_ICG20660_INT_PIN_CFG = 55,
    GSEN_ICG20660_INT_ENABLE = 56,
    GSEN_ICG20660_INT_STATUS = 58,
    GSEN_ICG20660_ACCEL_XOUT_H = 59,
    GSEN_ICG20660_ACCEL_XOUT_L = 60,
    GSEN_ICG20660_ACCEL_YOUT_H = 61,
    GSEN_ICG20660_ACCEL_YOUT_L = 62,
    GSEN_ICG20660_ACCEL_ZOUT_H = 63,
    GSEN_ICG20660_ACCEL_ZOUT_L = 64,
    GSEN_ICG20660_TEMP_OUT_H = 65,
    GSEN_ICG20660_TEMP_OUT_L = 66,
    GSEN_ICG20660_GYRO_XOUT_H = 67,
    GSEN_ICG20660_GYRO_XOUT_L = 68,
    GSEN_ICG20660_GYRO_YOUT_H = 69,
    GSEN_ICG20660_GYRO_YOUT_L = 70,
    GSEN_ICG20660_GYRO_ZOUT_H = 71,
    GSEN_ICG20660_GYRO_ZOUT_L = 72,
    GSEN_ICG20660_SIGNAL_PATH_RESET = 104,
    GSEN_ICG20660_ACCEL_INTEL_CTRL = 105,
    GSEN_ICG20660_USER_CTRL = 106,
    GSEN_ICG20660_PWR_MGMT_1 = 107,
    GSEN_ICG20660_PWR_MGMT_2 = 108,
    GSEN_ICG20660_FIFO_COUNTH = 114,
    GSEN_ICG20660_FIFO_COUNTL = 115,
    GSEN_ICG20660_FIFO_R_W = 116,
    GSEN_ICG20660_WHO_AM_I = 117,
    GSEN_ICG20660_XA_OFFSET_H = 119,
    GSEN_ICG20660_XA_OFFSET_L = 120,
    GSEN_ICG20660_YA_OFFSET_H = 122,
    GSEN_ICG20660_YA_OFFSET_L = 123,
    GSEN_ICG20660_ZA_OFFSET_H = 125,
    GSEN_ICG20660_ZA_OFFSET_L = 126,
};

struct gyro_info_s
{
    MI_U8 u8Div;
    GyroSensorGyroRange_e eGyroRange;
    GyroSensorAccelRange_e eAccelRange;
    MI_BOOL bEnFifoMode;
    MI_U8 u8FifoModeType;
    MI_S16 s16GX;
    MI_S16 s16GY;
    MI_S16 s16GZ;
    MI_S16 s16AX;
    MI_S16 s16AY;
    MI_S16 s16AZ;
    MI_S16 temp;
    MI_U16 u16FifoData[FIFO_MAX_CNT];
    MI_U16 u16FifoCnt;
};

typedef struct gyro_info_s gyro_info_t;

struct ms_cus_gyro_s
{
    app_i2c_cfg i2c_cfg;
    i2c_handle_t i2c_bus;
    MI_U16 u16DevId;
    int irqnumber;
    gyro_info_t gyroInfo;
    CamOsThread TaskHandle;
    CamOsCondition_t WorkTaskwaitqueue;
    MI_U8 u8IsrFlag;
    MI_U8 bEnable;
    CamOsTsem_t stGyroMutex;
};

typedef struct ms_cus_gyro_s ms_cus_gyro_t;

s32 WriteRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 value, ISP_I2C_FMT fmt);
s32 ReadRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 *val, ISP_I2C_FMT fmt);
s32 ReadRegisterBurst(u16 nr, u16 slaveAddr, u16 reg, u16 *value, s32 len, ISP_I2C_FMT fmt);
int camdriver_gpio_request(struct gpio_chip *chip, unsigned offset);
int camdriver_gpio_to_irq(struct gpio_chip *chip, unsigned offset);

static ms_cus_gyro_t gstgyrohandle[GYRO_DEV_NUM];

MI_S32 DrvSensorI2COpen3(struct _i2c_handle_t *handle, app_i2c_cfg *cfg)
{
    return 0;
}

MI_S32 DrvSensorI2CWrite3(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, MI_U16 reg, MI_U16 data)
{
    return WriteRegisterPair(0, cfg->address, reg, data, cfg->fmt);
}

MI_S32 DrvSensorI2CRead3(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, MI_U16 reg, volatile MI_U16 *data)
{
    return ReadRegisterPair(0, cfg->address, reg, (u16 *)data, cfg->fmt);
}

MI_S32 DrvSensorI2CArrayWrite3(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, MI_U32 len)
{
    u32 i, ret;

    for (i = 0; i < len; i++)
    {
        ret = WriteRegisterPair(0, cfg->address, pdata[i].reg, pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }
    return 0;
}

MI_S32 DrvSensorI2CArrayRead3(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY *pdata, MI_U32 len)
{
    u32 i, ret;

    for (i = 0; i < len; i++)
    {
        ret = ReadRegisterPair(0, cfg->address, pdata[i].reg, &pdata[i].data, cfg->fmt);
        if (ret != 0)
            return ret;
    }
    return 0;
}

MI_S32 DrvSensorI2CBurstWrite3(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, MI_U32 len)
{
    return 0;
}

MI_S32 DrvSensorI2CBurstRead3(struct _i2c_handle_t *handle, app_i2c_cfg *cfg, I2C_ARRAY_BURST *pdata, MI_U32 len)
{
    return ReadRegisterBurst(0, cfg->address, pdata->reg, pdata->data, len, cfg->fmt);
}

MI_S32 DrvSensorI2CClose3(struct _i2c_handle_t *handle)
{
    return 0;
}

int GyroSensor_IMPL_ReadGyro_XYZ(MI_U8 u8DevId, MI_S16 *ps16X, MI_S16 *ps16Y, MI_S16 *ps16Z)
{
    ms_cus_gyro_t *handle;

    if (u8DevId >= GYRO_DEV_NUM || !gstgyrohandle[u8DevId].bEnable)
        return -1;
    handle = &gstgyrohandle[u8DevId];

    CamOsTsemDown(&handle->stGyroMutex);
    *ps16X = handle->gyroInfo.s16GX;
    *ps16Y = handle->gyroInfo.s16GY;
    *ps16Z = handle->gyroInfo.s16GZ;
    CamOsTsemUp(&handle->stGyroMutex);
    return 0;
}

int GyroSensor_IMPL_ReadAccel_XYZ(MI_U8 u8DevId, MI_S16 *ps16X, MI_S16 *ps16Y, MI_S16 *ps16Z)
{
    ms_cus_gyro_t *handle;

    if (u8DevId >= GYRO_DEV_NUM || !gstgyrohandle[u8DevId].bEnable)
        return -1;
    handle = &gstgyrohandle[u8DevId];

    CamOsTsemDown(&handle->stGyroMutex);
    *ps16X = handle->gyroInfo.s16AX;
    *ps16Y = handle->gyroInfo.s16AY;
    *ps16Z = handle->gyroInfo.s16AZ;
    CamOsTsemUp(&handle->stGyroMutex);
    return 0;
}

int GyroSensor_IMPL_ReadTemp(MI_U8 u8DevId, MI_S16 *s16Temp)
{
    ms_cus_gyro_t *handle;

    if (u8DevId >= GYRO_DEV_NUM || !gstgyrohandle[u8DevId].bEnable)
        return -1;
    handle = &gstgyrohandle[u8DevId];

    CamOsTsemDown(&handle->stGyroMutex);
    *s16Temp = handle->gyroInfo.temp;
    CamOsTsemUp(&handle->stGyroMutex);
    return 0;
}

int GyroSensor_IMPL_ReadFifoData(MI_U8 u8DevId, MI_U16 *pu16FifoCnt, MI_U8 *pu8Data)
{
    ms_cus_gyro_t *handle;

    if (u8DevId >= GYRO_DEV_NUM || !gstgyrohandle[u8DevId].bEnable)
        return -1;
    handle = &gstgyrohandle[u8DevId];

    CamOsTsemDown(&handle->stGyroMutex);
    *pu16FifoCnt = handle->gyroInfo.u16FifoCnt;
    memcpy(pu8Data, handle->gyroInfo.u16FifoData, FIFO_MAX_CNT);
    CamOsTsemUp(&handle->stGyroMutex);
    return 0;
}

int Gyrosensor_IOControl(ms_cus_gyro_t *handle, MI_U8 cmd, MI_U8 *arg)
{
    MI_U16 val = 0;

    switch (cmd)
    {
        case GSEN_ICG20660_FIFO_EN:
            if (*arg & E_GYROSENSOR_XG_FIFO_EN)
                val |= E_GYROSENSOR_XG_FIFO_EN;
            if (*arg & E_GYROSENSOR_YG_FIFO_EN)
                val |= E_GYROSENSOR_YG_FIFO_EN;
            if (*arg & E_GYROSENSOR_ZG_FIFO_EN)
                val |= E_GYROSENSOR_ZG_FIFO_EN;
            if (*arg & E_GYROSENSOR_TEMP_FIFO_EN)
                val |= E_GYROSENSOR_TEMP_FIFO_EN;
            if (*arg & E_GYROSENSOR_ALL_ACCEL_FIFO_EN)
                val |= E_GYROSENSOR_ALL_ACCEL_FIFO_EN;
            CamOsPrintf("GyroSensor_FIFO_EN *arg  %d  val %d\r\n", *arg, val);
            handle->i2c_bus.i2c_tx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_FIFO_EN, val);
            handle->i2c_bus.i2c_tx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_USER_CTRL, 0x40);
            break;
        case GSEN_ICG20660_INT_ENABLE:
            if (*arg == 0)
            {
                handle->i2c_bus.i2c_tx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_INT_ENABLE, 0);
            }
            else
            {
                if (*arg & 0x10)
                    val |= 0x10;
                if (*arg & 0x1)
                    val |= 0x1;
                CamOsPrintf("GyroSensor_INT_EN *arg  %d  val %d\r\n", *arg, val);
                handle->i2c_bus.i2c_tx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_INT_ENABLE, val);
            }
            break;
        default:
            CamOsPrintf("[][][][][][][][][][][][][][][]\r\n");
            break;
    }
    return 0;
}

void Fsync_interrupt_func(u32 eIntNum, void *p1)
{
    ms_cus_gyro_t *handle = &gstgyrohandle[0];

    handle->u8IsrFlag = 1;
    CamOsConditionWakeUpAll(&handle->WorkTaskwaitqueue);
}

int Gyro_Icg20660_EnableInterrupt(ms_cus_gyro_t *handle, int GpioId)
{
    int irq;
    int ret;

    camdriver_gpio_request(NULL, GpioId);
    irq = camdriver_gpio_to_irq(NULL, GpioId);
    ret = CamOsIrqRequest(irq, (void *)Fsync_interrupt_func, "GYRO_FSYNC_INT", handle);
    if (ret != 0)
        DBG_ERR(389, "request irq fail..!\n");
    handle->irqnumber = irq;
    return 0;
}

static void Gyro_Icg20660_DisableInterrupt(int irqnumber)
{
    CamOsIrqFree(irqnumber, &gstgyrohandle[0]);
}

int Gyro_Icg20660_WorkThread(void *args)
{
    MI_U8 DevId = 0;
    ms_cus_gyro_t *handle = &gstgyrohandle[DevId];

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        MI_U16 irqstatus = 0;

        CamOsConditionTimedWait(&handle->WorkTaskwaitqueue, handle->u8IsrFlag, 1000);
        handle->u8IsrFlag = 0;
        handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_INT_STATUS, &irqstatus);
        CamOsTsemDown(&handle->stGyroMutex);
        if ((irqstatus & 0x10) && handle->gyroInfo.bEnFifoMode == TRUE)
        {
            I2C_ARRAY_BURST stI2cBurst;
            MI_U16 u16FIFOcntH = 0;
            MI_U16 u16FIFOcntL = 0;
            MI_U16 u16FIFOcnt;

            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_FIFO_COUNTH, &u16FIFOcntH);
            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_FIFO_COUNTL, &u16FIFOcntL);
            u16FIFOcnt = (u16FIFOcntH << 8) | u16FIFOcntL;
            if (u16FIFOcnt > FIFO_MAX_CNT)
            {
                CamOsPrintf("Fifo Cnt %d > Max %d \n", u16FIFOcnt, FIFO_MAX_CNT);
                u16FIFOcnt = FIFO_MAX_CNT;
            }
            memset(&stI2cBurst, 0, sizeof(stI2cBurst));
            stI2cBurst.reg = GSEN_ICG20660_FIFO_R_W;
            stI2cBurst.data = handle->gyroInfo.u16FifoData;
            handle->i2c_bus.i2c_burst_rx(&handle->i2c_bus, &handle->i2c_cfg, &stI2cBurst, u16FIFOcnt);
            handle->gyroInfo.u16FifoCnt = u16FIFOcnt;
        }
        if ((irqstatus & 0x1) && handle->gyroInfo.bEnFifoMode != TRUE)
        {
            MI_U16 ubValue_H, ubValue_L;

            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_GYRO_XOUT_H, &ubValue_H);
            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_GYRO_XOUT_L, &ubValue_L);
            handle->gyroInfo.s16GX = (ubValue_H << 8) + ubValue_L;
            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_GYRO_YOUT_H, &ubValue_H);
            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_GYRO_YOUT_L, &ubValue_L);
            handle->gyroInfo.s16GY = (ubValue_H << 8) + ubValue_L;
            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_GYRO_ZOUT_H, &ubValue_H);
            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_GYRO_ZOUT_L, &ubValue_L);
            handle->gyroInfo.s16GZ = (ubValue_H << 8) + ubValue_L;
            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_ACCEL_XOUT_H, &ubValue_H);
            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_ACCEL_XOUT_L, &ubValue_L);
            handle->gyroInfo.s16AX = (ubValue_H << 8) + ubValue_L;
            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_ACCEL_YOUT_H, &ubValue_H);
            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_ACCEL_YOUT_L, &ubValue_L);
            handle->gyroInfo.s16AY = (ubValue_H << 8) + ubValue_L;
            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_ACCEL_ZOUT_H, &ubValue_H);
            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_ACCEL_ZOUT_L, &ubValue_L);
            handle->gyroInfo.s16AZ = (ubValue_H << 8) + ubValue_L;
            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_TEMP_OUT_H, &ubValue_H);
            handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_TEMP_OUT_L, &ubValue_L);
            handle->gyroInfo.temp = (ubValue_H << 8) + ubValue_L;
        }
        CamOsTsemUp(&handle->stGyroMutex);
    }
    return 0;
}

int GyroSensor_IMPL_SetSampleRateDiv(MI_U8 u8DevId, MI_U8 u8Div)
{
    int status = 0;
    ms_cus_gyro_t *handle;

    if (u8DevId >= GYRO_DEV_NUM)
        return -1;
    handle = &gstgyrohandle[u8DevId];
    handle->gyroInfo.u8Div = u8Div;
    status |= handle->i2c_bus.i2c_tx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_SMPLRT_DIV, u8Div);
    return status;
}

int GyroSensor_IMPL_SetAccelRange(MI_U8 u8DevId, GyroSensorAccelRange_e eFullScaleRange)
{
    MI_U16 ubValue;
    int status = 0;
    ms_cus_gyro_t *handle;

    if (u8DevId >= GYRO_DEV_NUM)
        return -1;
    handle = &gstgyrohandle[u8DevId];
    handle->gyroInfo.eAccelRange = eFullScaleRange;
    status |= handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_ACCEL_CONFIG, &ubValue);
    switch (eFullScaleRange)
    {
        case E_GYROSENSOR_ACCEL_RANGE_2G:
            ubValue |= E_GYROSENSOR_ACCEL_RANGE_2G;
            break;
        case E_GYROSENSOR_ACCEL_RANGE_4G:
            ubValue |= E_GYROSENSOR_ACCEL_RANGE_4G;
            break;
        case E_GYROSENSOR_ACCEL_RANGE_8G:
            ubValue |= E_GYROSENSOR_ACCEL_RANGE_8G;
            break;
        default:
            CamOsPrintf("[%s]:%d, err range %d, use default 2G \n", __FUNCTION__, 552, eFullScaleRange);
            break;
    }
    status |= handle->i2c_bus.i2c_tx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_ACCEL_CONFIG, ubValue);
    return status;
}

int GyroSensor_IMPL_GetAccelRange(MI_U8 u8DevId, GyroSensorAccelRange_e *peFullScaleRange)
{
    MI_U16 ubValue;
    int status = 0;
    ms_cus_gyro_t *handle;

    if (u8DevId >= GYRO_DEV_NUM)
        return -1;
    handle = &gstgyrohandle[u8DevId];
    status |= handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_ACCEL_CONFIG, &ubValue);
    switch (ubValue)
    {
        case E_GYROSENSOR_ACCEL_RANGE_2G:
            *peFullScaleRange = E_GYROSENSOR_ACCEL_RANGE_2G;
            break;
        case E_GYROSENSOR_ACCEL_RANGE_4G:
            *peFullScaleRange = E_GYROSENSOR_ACCEL_RANGE_4G;
            break;
        case E_GYROSENSOR_ACCEL_RANGE_8G:
            *peFullScaleRange = E_GYROSENSOR_ACCEL_RANGE_8G;
            break;
        default:
            CamOsPrintf("[%s]:%d, err range %d, use default 2G \n", __FUNCTION__, 584, ubValue);
            *peFullScaleRange = E_GYROSENSOR_ACCEL_RANGE_2G;
            break;
    }
    return status;
}

int GyroSensor_IMPL_SetGyroRange(MI_U8 u8DevId, GyroSensorGyroRange_e eFullScaleRange)
{
    MI_U16 ubValue;
    int status = 0;
    ms_cus_gyro_t *handle;

    if (u8DevId >= GYRO_DEV_NUM)
        return -1;
    handle = &gstgyrohandle[u8DevId];
    handle->gyroInfo.eGyroRange = eFullScaleRange;
    status |= handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_GYRO_CONFIG, &ubValue);
    ubValue &= ~E_GYROSENSOR_GYRO_RANGE_MASK;
    switch (eFullScaleRange)
    {
        case E_GYROSENSOR_GYRO_RANGE_125:
            ubValue |= E_GYROSENSOR_GYRO_RANGE_125;
            break;
        case E_GYROSENSOR_GYRO_RANGE_250:
            ubValue |= E_GYROSENSOR_GYRO_RANGE_250;
            break;
        case E_GYROSENSOR_GYRO_RANGE_500:
            ubValue |= E_GYROSENSOR_GYRO_RANGE_500;
            break;
        default:
            CamOsPrintf("[%s]:%d, err range %d, use default 125 \n", __FUNCTION__, 619, eFullScaleRange);
            break;
    }
    status |= handle->i2c_bus.i2c_tx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_GYRO_CONFIG, ubValue);
    return status;
}

int GyroSensor_IMPL_GetGyroRange(MI_U8 u8DevId, GyroSensorGyroRange_e *peFullScaleRange)
{
    MI_U16 ubValue, ubRange;
    int status = 0;
    ms_cus_gyro_t *handle;

    if (u8DevId >= GYRO_DEV_NUM)
        return -1;
    handle = &gstgyrohandle[u8DevId];
    status |= handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_GYRO_CONFIG, &ubValue);
    ubRange = ubValue & E_GYROSENSOR_GYRO_RANGE_MASK;
    switch (ubRange)
    {
        case E_GYROSENSOR_GYRO_RANGE_125:
            *peFullScaleRange = E_GYROSENSOR_GYRO_RANGE_125;
            break;
        case E_GYROSENSOR_GYRO_RANGE_250:
            *peFullScaleRange = E_GYROSENSOR_GYRO_RANGE_250;
            break;
        case E_GYROSENSOR_GYRO_RANGE_500:
            *peFullScaleRange = E_GYROSENSOR_GYRO_RANGE_500;
            break;
        default:
            CamOsPrintf("[%s]:%d, err range %d, use default 125 \n", __FUNCTION__, 653, ubRange);
            *peFullScaleRange = E_GYROSENSOR_GYRO_RANGE_125;
            break;
    }
    return status;
}

int GyroSensor_IMPL_GetGyroSensitivity(MI_U8 u8DevId, MI_U16 *pu16SensitivityDen, MI_U16 *pu16SensitivityMol)
{
    ms_cus_gyro_t *handle;
    GyroSensorGyroRange_e eRange = E_GYROSENSOR_GYRO_RANGE_MASK;

    if (u8DevId >= GYRO_DEV_NUM || !gstgyrohandle[u8DevId].bEnable)
        return -1;
    handle = &gstgyrohandle[u8DevId];
    GyroSensor_IMPL_GetGyroRange(u8DevId, &eRange);
    if (eRange != handle->gyroInfo.eGyroRange)
        CamOsPrintf("[%s]:%d, read range %d, set range %d \n", __FUNCTION__, 673, eRange, handle->gyroInfo.eGyroRange);
    switch (eRange)
    {
        case E_GYROSENSOR_GYRO_RANGE_125:
            *pu16SensitivityDen = 262;
            *pu16SensitivityMol = 0;
            break;
        case E_GYROSENSOR_GYRO_RANGE_250:
            *pu16SensitivityDen = 131;
            *pu16SensitivityMol = 0;
            break;
        case E_GYROSENSOR_GYRO_RANGE_500:
            *pu16SensitivityDen = 65;
            *pu16SensitivityMol = 500;
            break;
        default:
            CamOsPrintf("[%s]:%d, range %d err\n", __FUNCTION__, 694, eRange);
            break;
    }
    return 0;
}

int GyroSensor_IMPL_GetAccelSensitivity(MI_U8 u8DevId, MI_U16 *pu16SensitivityDen, MI_U16 *pu16SensitivityMol)
{
    ms_cus_gyro_t *handle;
    GyroSensorAccelRange_e eRange = E_GYROSENSOR_ACCEL_RANGE_2G;

    if (u8DevId >= GYRO_DEV_NUM || !gstgyrohandle[u8DevId].bEnable)
        return -1;
    handle = &gstgyrohandle[u8DevId];
    GyroSensor_IMPL_GetAccelRange(u8DevId, &eRange);
    if (eRange != handle->gyroInfo.eAccelRange)
        CamOsPrintf("[%s]:%d, read range %d, set range %d \n", __FUNCTION__, 712, eRange, handle->gyroInfo.eAccelRange);
    switch (eRange)
    {
        case E_GYROSENSOR_ACCEL_RANGE_2G:
            *pu16SensitivityDen = 16384;
            *pu16SensitivityMol = 0;
            break;
        case E_GYROSENSOR_ACCEL_RANGE_4G:
            *pu16SensitivityDen = 8192;
            *pu16SensitivityMol = 0;
            break;
        case E_GYROSENSOR_ACCEL_RANGE_8G:
            *pu16SensitivityDen = 4096;
            *pu16SensitivityMol = 0;
            break;
        case E_GYROSENSOR_ACCEL_RANGE_16G:
            *pu16SensitivityDen = 2048;
            *pu16SensitivityMol = 0;
            break;
        default:
            CamOsPrintf("[%s]:%d, range %d err\n", __FUNCTION__, 738, eRange);
            break;
    }
    return 0;
}

int GyroSensor_IMPL_EnableDev(MI_U8 u8DevId, MI_BOOL bEnFifoMode, MI_U8 u8FifoModeType)
{
    MI_U8 arg = 0;
    int status = 0;
    ms_cus_gyro_t *handle;

    if (u8DevId >= GYRO_DEV_NUM)
        return -1;
    handle = &gstgyrohandle[u8DevId];
    handle->gyroInfo.bEnFifoMode = bEnFifoMode;
    handle->gyroInfo.u8FifoModeType = u8FifoModeType;
    status |= handle->i2c_bus.i2c_tx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_CONFIG, 0x1);
    status |= handle->i2c_bus.i2c_tx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_INT_PIN_CFG, 0x10);
    if (handle->gyroInfo.bEnFifoMode == TRUE)
    {
        arg = u8FifoModeType;
        status |= Gyrosensor_IOControl(handle, GSEN_ICG20660_FIFO_EN, &arg);
        arg = 0x10;
    }
    else
    {
        arg = 0x1;
    }
    status |= Gyrosensor_IOControl(handle, GSEN_ICG20660_INT_ENABLE, &arg);
    handle->bEnable = TRUE;
    CamOsPrintf(">>>>>>>>>>>Set RateDiv  %d \n", handle->gyroInfo.u8Div);
    CamOsPrintf(">>>>>>>>>>>Set AccelRange  %d \n", handle->gyroInfo.eAccelRange);
    CamOsPrintf(">>>>>>>>>>>Set GyroRange  %d \n", handle->gyroInfo.eGyroRange);
    CamOsPrintf(">>>>>>>>>>>EnFifoMode %d, FifoMode Type  %d \n", handle->gyroInfo.bEnFifoMode, handle->gyroInfo.u8FifoModeType);
    return status;
}

MI_S32 Gyro_Icg20660_Init(void)
{
    int status = 0;
    ms_cus_gyro_t *handle = &gstgyrohandle[0];
    CamOsThreadAttrb_t tAttr;

    handle->i2c_cfg.address = 0xd0;
    handle->i2c_cfg.mode = I2C_NORMAL_MODE;
    handle->i2c_cfg.fmt = I2C_FMT_A8D8;
    handle->i2c_cfg.speed = 240000;
    handle->i2c_bus.nSensorID = 0;
    handle->i2c_bus.i2c_open = DrvSensorI2COpen3;
    handle->i2c_bus.i2c_tx = DrvSensorI2CWrite3;
    handle->i2c_bus.i2c_rx = DrvSensorI2CRead3;
    handle->i2c_bus.i2c_array_tx = DrvSensorI2CArrayWrite3;
    handle->i2c_bus.i2c_burst_tx = DrvSensorI2CBurstWrite3;
    handle->i2c_bus.i2c_burst_rx = DrvSensorI2CBurstRead3;
    handle->i2c_bus.i2c_array_rx = DrvSensorI2CArrayRead3;
    handle->i2c_bus.i2c_close = DrvSensorI2CClose3;

    status |= handle->i2c_bus.i2c_rx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_WHO_AM_I, &handle->u16DevId);
    CamOsPrintf("DevId >>>>>>> %d \n", handle->u16DevId);
    status |= handle->i2c_bus.i2c_tx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_PWR_MGMT_1, 0x80);
    CamOsMsSleep(10);
    status |= handle->i2c_bus.i2c_tx(&handle->i2c_bus, &handle->i2c_cfg, GSEN_ICG20660_PWR_MGMT_1, 0x1);
    Gyro_Icg20660_EnableInterrupt(handle, GYRO_INT_GPIO);
    handle->u8IsrFlag = 0;
    CamOsConditionInit(&handle->WorkTaskwaitqueue);
    CamOsTsemInit(&handle->stGyroMutex, 1);

    tAttr.szName = "GyroWorkThread";
    tAttr.nPriority = 70;
    tAttr.nStackSize = 2048;
    CamOsThreadCreate(&handle->TaskHandle, &tAttr, (void *)Gyro_Icg20660_WorkThread, handle);
    return 0;
}

MI_S32 Gyro_Icg20660_Deinit(void)
{
    ms_cus_gyro_t *handle = &gstgyrohandle[0];

    CamOsThreadStop(handle->TaskHandle);
    Gyro_Icg20660_DisableInterrupt(handle->irqnumber);
    CamOsTsemDeinit(&handle->stGyroMutex);
    memset(handle, 0, sizeof(ms_cus_gyro_t));
    return 0;
}
