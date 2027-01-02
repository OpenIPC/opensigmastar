#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_module.h"
#include "mi_gyro_datatype.h"
#include "gyro_ioctl.h"
#include "mi_print.h"
#include "mi_gyro_impl.h"

static DEFINE_MUTEX(mutex);

int GyroSensor_IOCTL_SetSampleRateDiv(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    GYRO_SampleRateDiv_t *pstSetSampleRateDiv = (GYRO_SampleRateDiv_t *)ptr;
    MI_U8 u8DevId = pstSetSampleRateDiv->u8Devid;
    MI_U8 u8Div = pstSetSampleRateDiv->u8Div;

    AUTO_LOCK(env, mutex);
    s32Ret = GyroSensor_IMPL_SetSampleRateDiv(u8DevId, u8Div);
    return s32Ret;
}

int GyroSensor_IOCTL_SetGyroRange(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    GYRO_GyroRange_t *pstSetGyroRange = (GYRO_GyroRange_t *)ptr;
    MI_U8 u8DevId = pstSetGyroRange->u8Devid;
    GyroSensorGyroRange_e eGyroRange = pstSetGyroRange->eGyroRange;

    AUTO_LOCK(env, mutex);
    s32Ret = GyroSensor_IMPL_SetGyroRange(u8DevId, eGyroRange);
    return s32Ret;
}

int GyroSensor_IOCTL_GetGyroRange(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    GYRO_GyroRange_t *pstGetGyroRange = (GYRO_GyroRange_t *)ptr;
    MI_U8 u8DevId = pstGetGyroRange->u8Devid;

    AUTO_LOCK(env, mutex);
    s32Ret = GyroSensor_IMPL_GetGyroRange(u8DevId, &pstGetGyroRange->eGyroRange);
    return s32Ret;
}

int GyroSensor_IOCTL_GetGyroSensitivity(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    GYRO_Sensitivity_t *pstGetGyroSensitivity = (GYRO_Sensitivity_t *)ptr;
    MI_U8 u8DevId = pstGetGyroSensitivity->u8Devid;

    AUTO_LOCK(env, mutex);
    s32Ret = GyroSensor_IMPL_GetGyroSensitivity(u8DevId, &pstGetGyroSensitivity->u16SensitivityDen, &pstGetGyroSensitivity->u16SensitivityMol);
    return s32Ret;
}

int GyroSensor_IOCTL_ReadGyro_XYZ(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    GYRO_GyroXYZ_t *pstReadGyro_XYZ = (GYRO_GyroXYZ_t *)ptr;
    MI_U8 u8DevId = pstReadGyro_XYZ->u8Devid;

    AUTO_LOCK(env, mutex);
    s32Ret = GyroSensor_IMPL_ReadGyro_XYZ(u8DevId, &pstReadGyro_XYZ->s16x, &pstReadGyro_XYZ->s16y, &pstReadGyro_XYZ->s16z);
    return s32Ret;
}

int GyroSensor_IOCTL_SetAccelRange(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    GYRO_AccelRange_t *pstSetAccelRange = (GYRO_AccelRange_t *)ptr;
    MI_U8 u8DevId = pstSetAccelRange->u8Devid;

    AUTO_LOCK(env, mutex);
    s32Ret = GyroSensor_IMPL_SetAccelRange(u8DevId, pstSetAccelRange->eAccelRange);
    return s32Ret;
}

int GyroSensor_IOCTL_GetAccelRange(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    GYRO_AccelRange_t *pstGetAccelRange = (GYRO_AccelRange_t *)ptr;
    MI_U8 u8DevId = pstGetAccelRange->u8Devid;

    AUTO_LOCK(env, mutex);
    s32Ret = GyroSensor_IMPL_GetAccelRange(u8DevId, &pstGetAccelRange->eAccelRange);
    return s32Ret;
}

int GyroSensor_IOCTL_GetAccelSensitivity(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    GYRO_Sensitivity_t *pstGetAccelSensitivity = (GYRO_Sensitivity_t *)ptr;
    MI_U8 u8DevId = pstGetAccelSensitivity->u8Devid;

    AUTO_LOCK(env, mutex);
    s32Ret = GyroSensor_IMPL_GetAccelSensitivity(u8DevId, &pstGetAccelSensitivity->u16SensitivityDen, &pstGetAccelSensitivity->u16SensitivityMol);
    return s32Ret;
}

int GyroSensor_IOCTL_ReadAccel_XYZ(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    GYRO_AccelXYZ_t *pstReadAccel_XYZ = (GYRO_AccelXYZ_t *)ptr;
    MI_U8 u8DevId = pstReadAccel_XYZ->u8Devid;

    AUTO_LOCK(env, mutex);
    s32Ret = GyroSensor_IMPL_ReadAccel_XYZ(u8DevId, &pstReadAccel_XYZ->s16x, &pstReadAccel_XYZ->s16y, &pstReadAccel_XYZ->s16z);
    return s32Ret;
}

int GyroSensor_IOCTL_ReadTemp(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    GYRO_ReadTemp_t *pstReadTemp = (GYRO_ReadTemp_t *)ptr;
    MI_U8 u8DevId = pstReadTemp->u8Devid;

    AUTO_LOCK(env, mutex);
    s32Ret = GyroSensor_IMPL_ReadTemp(u8DevId, &pstReadTemp->s16temp);
    return s32Ret;
}

int GyroSensor_IOCTL_EnableDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    Gyro_EnableDev_t *pstEnableDev = (Gyro_EnableDev_t *)ptr;
    MI_U8 u8DevId = pstEnableDev->u8Devid;

    AUTO_LOCK(env, mutex);
    s32Ret = GyroSensor_IMPL_EnableDev(u8DevId, pstEnableDev->bEnFifoMode, pstEnableDev->u8FifoModeType);
    return s32Ret;
}

int GyroSensor_IOCTL_ReadFifoData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    Gyro_ReadFifoData_t *pstReadFifoData = (Gyro_ReadFifoData_t *)ptr;
    MI_U8 u8DevId = pstReadFifoData->u8DevId;

    AUTO_LOCK(env, mutex);
    s32Ret = GyroSensor_IMPL_ReadFifoData(u8DevId, &pstReadFifoData->u16FifoCnt, pstReadFifoData->u8Data);
    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    GyroSensor_IOCTL_SetSampleRateDiv,
    GyroSensor_IOCTL_SetGyroRange,
    GyroSensor_IOCTL_GetGyroRange,
    GyroSensor_IOCTL_GetGyroSensitivity,
    GyroSensor_IOCTL_ReadGyro_XYZ,
    GyroSensor_IOCTL_SetAccelRange,
    GyroSensor_IOCTL_GetAccelRange,
    GyroSensor_IOCTL_GetAccelSensitivity,
    GyroSensor_IOCTL_ReadAccel_XYZ,
    GyroSensor_IOCTL_ReadTemp,
    GyroSensor_IOCTL_EnableDev,
    GyroSensor_IOCTL_ReadFifoData,
};

static void mi_gyro_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

/* the open files: the first sets the module up, the last takes it down. Under the mutex, as both run with it */
static int s_clients;

static void mi_gyro_process_init(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    if (!s_clients++)
        Gyro_Icg20660_Init();
}

static void mi_gyro_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    if (!--s_clients)
        Gyro_Icg20660_Deinit();
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");

MI_MODULE_DECLARE(gyro, "20210913182137", ioctl_table, ARRAY_SIZE(ioctl_table), mi_gyro_insmod, mi_gyro_process_init, mi_gyro_process_exit, NULL, NULL);
