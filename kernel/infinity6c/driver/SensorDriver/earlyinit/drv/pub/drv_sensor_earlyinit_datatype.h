#ifndef _DRIVER_SENSORDRIVER_EARLYINIT_DRV_PUB_DRV_SENSOR_EARLYINIT_DATATYPE_H_
#define _DRIVER_SENSORDRIVER_EARLYINIT_DRV_PUB_DRV_SENSOR_EARLYINIT_DATATYPE_H_


typedef enum
{
    E_EARLYINIT_SNR_BAYER_RG = 0,
    E_EARLYINIT_SNR_BAYER_GR = 1,
    E_EARLYINIT_SNR_BAYER_BG = 2,
    E_EARLYINIT_SNR_BAYER_GB = 3,
} EarlyInitSensorBayerId_e;

typedef enum
{
    EARLYINIT_DATAPRECISION_8 = 0,
    EARLYINIT_DATAPRECISION_10 = 1,
    EARLYINIT_DATAPRECISION_16 = 2,
    EARLYINIT_DATAPRECISION_12 = 3,
    EARLYINIT_DATAPRECISION_14 = 4,
} EarlyInitSensorDataPrecision_e;

typedef enum
{
    EARLYINIT_BUS_TYPE_PARL = 0,
    EARLYINIT_BUS_TYPE_MIPI = 1,
    EARLYINIT_BUS_TYPE_BT601 = 2,
    EARLYINIT_BUS_TYPE_BT656 = 3,
    EARLYINIT_BUS_TYPE_BT1120 = 4,
} EarlyInitSensorBusType_e;

typedef struct
{
    EarlyInitSensorBayerId_e eBayerID;
    EarlyInitSensorDataPrecision_e ePixelDepth;
    EarlyInitSensorBusType_e eIfBusType;
    unsigned int u32Width;
    unsigned int u32Height;
    unsigned int u32FpsX1000;
    unsigned int u32ShutterUs;
    unsigned int u32GainX1024;
    unsigned int u32ShutterShortUs;
    unsigned int u32GainShortX1024;
    unsigned char u8ResId;
    unsigned char u8HdrMode;
    unsigned int u32TimeoutMs;
} EarlyInitSensorInfo_t;

#endif
