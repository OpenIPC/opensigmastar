#include <linux/module.h>
#include "drv_sensor_if.h"
#include "mi_sensor_internal.h"
#include "sensor_drv_math.h"

EXPORT_SYMBOL(g_mi_sensor_internal_apis);

EXPORT_SYMBOL(DRV_SENSOR_IfRegisterSensorDriver);
EXPORT_SYMBOL(DRV_SENSOR_IfRegisterSensorDriverEx);
EXPORT_SYMBOL(DRV_SENSOR_IfRegisterSensorI2CSlaveId);
EXPORT_SYMBOL(DRV_SENSOR_IfRegisterPlaneDriver);
EXPORT_SYMBOL(DRV_SENSOR_IfRegisterPlaneDriverEx);
EXPORT_SYMBOL(DRV_SENSOR_IfRegisterPlaneI2CSlaveId);
EXPORT_SYMBOL(DRV_SENSOR_IfRelease);
EXPORT_SYMBOL(DRV_SENSOR_IfRegisterVcmDriver);
EXPORT_SYMBOL(DRV_SENSOR_IfReleaseVcmDriver);
EXPORT_SYMBOL(DRV_SENSOR_IfSensorHandleVer);
EXPORT_SYMBOL(DRV_SENSOR_IfSensorIFVer);
EXPORT_SYMBOL(DRV_SENSOR_IfSensorI2CVer);

EXPORT_SYMBOL(EXT_log_2);
EXPORT_SYMBOL(intlog10);
EXPORT_SYMBOL(round_float);
EXPORT_SYMBOL(base2_exp_float_pow);
