#include <linux/module.h>
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "../interface/include/sensor/drv_ss_cus_sensor.h"
#include "../impl/sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../impl/sensor/hal/pub/hal_sensor_if_pub.h"

EXPORT_SYMBOL(HalSnrSetIoPad);
EXPORT_SYMBOL(HalSnrSetPdwn);
EXPORT_SYMBOL(HalSnrSetRst);
EXPORT_SYMBOL(DRV_SENSOR_IF_SetSensorMCLK);
MODULE_DESCRIPTION("SigmaStar Ifado media driver, rebuilt from the vendor's binary");
MODULE_LICENSE("GPL");
