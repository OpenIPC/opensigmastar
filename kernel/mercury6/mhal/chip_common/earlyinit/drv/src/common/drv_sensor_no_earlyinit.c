#include "cam_os_wrapper.h"
#include "../../../hal/pub/hal_earlyinit_cmdq.h"
#include "../../pub/drv_sensor_earlyinit.h"

unsigned long SensorEarlyInitGenTable(CmdQTable_t *pTable, unsigned long nTableSize, unsigned long nShutterUs, unsigned long nSensorGainX1024, unsigned long nFpsX1000, EARLY_INIT_I2CM_e eI2cBus, EARLY_INIT_SN_PAD_e eSensorPad);
void rtk_sensor_early_init_ex3(EARLY_INIT_SN_PAD_e eSensorPad, const EarlyInitParam_t *pParam);
void rtk_sensor_early_init_stop(EARLY_INIT_SN_PAD_e eSensorPad);
int rtk_sensor_early_init_check_ready(EARLY_INIT_SN_PAD_e eSensorPad);
void rtk_sensor_timing_gpio(unsigned char en);
EarlyInitStatus_e DrvEarlyInitGetStatus(void);
int DrvEarlyInitGetSnrInfo(EARLY_INIT_SN_PAD_e eSensorPad, EarlyInitSensorInfo_t *pInfo);

unsigned long SensorEarlyInitGenTable(CmdQTable_t *pTable, unsigned long nTableSize, unsigned long nShutterUs, unsigned long nSensorGainX1024, unsigned long nFpsX1000, EARLY_INIT_I2CM_e eI2cBus, EARLY_INIT_SN_PAD_e eSensorPad)
{
    return 0;
}

void rtk_sensor_early_init_ex2(const EarlyInitParam_t *pParam)
{
}

void rtk_sensor_early_init_ex3(EARLY_INIT_SN_PAD_e eSensorPad, const EarlyInitParam_t *pParam)
{
}

void rtk_sensor_early_init_stop(EARLY_INIT_SN_PAD_e eSensorPad)
{
}

int rtk_sensor_early_init_check_ready(EARLY_INIT_SN_PAD_e eSensorPad)
{
    return -1;
}
EXPORT_SYMBOL(rtk_sensor_early_init_check_ready);

void rtk_sensor_timing_gpio(unsigned char en)
{
}

inline EarlyInitStatus_e DrvEarlyInitGetStatusEx(EARLY_INIT_SN_PAD_e eSensorPad)
{
    return E_EARLYINIT_NOT_SUPPORT;
}

EarlyInitStatus_e DrvEarlyInitGetStatus(void)
{
    return E_EARLYINIT_NOT_SUPPORT;
}
EXPORT_SYMBOL(DrvEarlyInitGetStatus);

int DrvEarlyInitGetSnrInfo(EARLY_INIT_SN_PAD_e eSensorPad, EarlyInitSensorInfo_t *pInfo)
{
    return -1;
}
