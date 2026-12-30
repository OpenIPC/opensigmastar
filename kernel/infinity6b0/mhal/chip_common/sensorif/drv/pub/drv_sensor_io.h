#ifndef _MHAL_CHIP_COMMON_SENSORIF_DRV_PUB_DRV_SENSOR_IO_H_
#define _MHAL_CHIP_COMMON_SENSORIF_DRV_PUB_DRV_SENSOR_IO_H_

#include "../../../../sensordriver/sensor_i2c_api.h"
#include "../../../../include/sensorif/mhal_sensorif_datatype.h"

union SENSOR_IOCTL_CMD
{
    struct
    {
        unsigned int nSNRPadID;
        MHal_SNR_Info_t tSensorInfo;
    } SensorIoInfo_t;
    struct
    {
        unsigned int nSNRPadID;
        unsigned int nPlaneID;
        MHal_SNR_PlaneInfo_t tSensorPlaneInfo;
    } SensorIoPlaneInfo_t;
    struct
    {
        unsigned int nSNRPadID;
        unsigned int nPlaneMode;
    } SensorIoSetPlaneMode_t;
    struct
    {
        unsigned int nID;
        unsigned int nValue;
        unsigned int nValue1;
    } SensorIoSimple_t;
    struct
    {
        unsigned int nChn;
        unsigned int nGain;
    } SensorIoSetGain_t;
    struct
    {
        unsigned int nSNRPadID;
        unsigned int nResIdx;
        MHal_SNR_Res_t tRes;
    } SensorIoGetRes_t;
    struct
    {
        short unsigned int nr;
        short unsigned int slaveAddr;
        short unsigned int reg;
        short unsigned int value;
        ISP_I2C_FMT fmt;
    } SensorIoI2CRW_t;
};

typedef union SENSOR_IOCTL_CMD SensorIoCmd_u;

#endif
