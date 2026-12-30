#ifndef _CHIP_COMMON_SENSORIF_DRV_PUB_DRV_SENSOR_IO_H_
#define _CHIP_COMMON_SENSORIF_DRV_PUB_DRV_SENSOR_IO_H_

#include "../../../../include/sensorif/mhal_sensorif_datatype.h"
#include "../../../../sensordriver/sensor_i2c_api.h"
#include "int-ll64.h"

union SENSOR_IOCTL_CMD
{
    struct
    {
        u32 nSNRPadID;
        MHal_SNR_Info_t tSensorInfo;
    } SensorIoInfo_t;
    struct
    {
        u32 nSNRPadID;
        u32 nPlaneID;
        MHal_SNR_PlaneInfo_t tSensorPlaneInfo;
    } SensorIoPlaneInfo_t;
    struct
    {
        u32 nSNRPadID;
        u32 nPlaneMode;
    } SensorIoSetPlaneMode_t;
    struct
    {
        u32 nID;
        u32 nValue;
        u32 nValue1;
    } SensorIoSimple_t;
    struct
    {
        u32 nChn;
        u32 nGain;
    } SensorIoSetGain_t;
    struct
    {
        u32 nSNRPadID;
        u32 nResIdx;
        MHal_SNR_Res_t tRes __attribute__((aligned(4)));
    } __attribute__((aligned(4))) SensorIoGetRes_t __attribute__((aligned(1)));
    struct
    {
        u16 nr;
        u16 slaveAddr;
        u16 reg;
        u16 value;
        ISP_I2C_FMT fmt;
    } SensorIoI2CRW_t;
} __attribute__((packed));

typedef union SENSOR_IOCTL_CMD SensorIoCmd_u;

#endif
