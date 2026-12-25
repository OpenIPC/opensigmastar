#include <linux/module.h>
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "../interface/include/sensor/drv_ss_cus_sensor.h"
#include "../impl/sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../impl/sensor/hal/pub/hal_sensor_if_pub.h"
#include "../interface/include/sys/mi_sys_internal.h"
#include "../interface/include/internal/kernel/mi_module_ioctl.h"
#include "../interface/include/internal/kernel/mi_print.h"

EXPORT_SYMBOL(HalSnrSetIoPad);
EXPORT_SYMBOL(HalSnrSetPdwn);
EXPORT_SYMBOL(HalSnrSetRst);
EXPORT_SYMBOL(DRV_SENSOR_IF_SetSensorMCLK);
EXPORT_SYMBOL(MI_DEVICE_GetProcModuleDir);
EXPORT_SYMBOL(MI_DEVICE_Register);
EXPORT_SYMBOL(MI_DEVICE_SetProcHalDir_Tag);
EXPORT_SYMBOL(MI_DEVICE_Unregister);
EXPORT_SYMBOL(MI_SYS_Proc_FuncName);
EXPORT_SYMBOL(MI_SYS_Proc_Print);
EXPORT_SYMBOL(debug_show);
EXPORT_SYMBOL(debug_write);
EXPORT_SYMBOL(g_mi_sys_internal_apis);
EXPORT_SYMBOL(number_show);
EXPORT_SYMBOL(number_write);
EXPORT_SYMBOL(version_show);
MODULE_DESCRIPTION("SigmaStar Ifado media driver, rebuilt from the vendor's binary");
MODULE_LICENSE("GPL");
