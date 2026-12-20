#define __KERNEL__
#include "mi_common_datatype.h"
#undef __KERNEL__
#include <stddef.h>
#include "cam_os_wrapper.h"
#include "gyro_ioctl.h"
#include "mi_syscall.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#undef __CONCAT
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(struct mi_device_attr_s, 8);
CHECK_OFF(struct mi_device_attr_s, midev_fd, 0);
CHECK_OFF(struct mi_device_attr_s, mipid, 4);
CHECK_SIZE(mi_device_attr_t, 8);
CHECK_OFF(mi_device_attr_t, midev_fd, 0);
CHECK_OFF(mi_device_attr_t, mipid, 4);
CHECK_SIZE(struct GYRO_SampleRateDiv_s, 2);
CHECK_OFF(struct GYRO_SampleRateDiv_s, u8Devid, 0);
CHECK_OFF(struct GYRO_SampleRateDiv_s, u8Div, 1);
CHECK_SIZE(GYRO_SampleRateDiv_t, 2);
CHECK_OFF(GYRO_SampleRateDiv_t, u8Devid, 0);
CHECK_OFF(GYRO_SampleRateDiv_t, u8Div, 1);
CHECK_SIZE(struct GYRO_GyroRange_s, 8);
CHECK_OFF(struct GYRO_GyroRange_s, u8Devid, 0);
CHECK_OFF(struct GYRO_GyroRange_s, eGyroRange, 4);
CHECK_SIZE(GYRO_GyroRange_t, 8);
CHECK_OFF(GYRO_GyroRange_t, u8Devid, 0);
CHECK_OFF(GYRO_GyroRange_t, eGyroRange, 4);
CHECK_SIZE(struct GYRO_Sensitivity_s, 6);
CHECK_OFF(struct GYRO_Sensitivity_s, u8Devid, 0);
CHECK_OFF(struct GYRO_Sensitivity_s, u16SensitivityDen, 2);
CHECK_OFF(struct GYRO_Sensitivity_s, u16SensitivityMol, 4);
CHECK_SIZE(GYRO_Sensitivity_t, 6);
CHECK_OFF(GYRO_Sensitivity_t, u8Devid, 0);
CHECK_OFF(GYRO_Sensitivity_t, u16SensitivityDen, 2);
CHECK_OFF(GYRO_Sensitivity_t, u16SensitivityMol, 4);
CHECK_SIZE(struct GYRO_GyroXYZ_s, 8);
CHECK_OFF(struct GYRO_GyroXYZ_s, u8Devid, 0);
CHECK_OFF(struct GYRO_GyroXYZ_s, s16x, 2);
CHECK_OFF(struct GYRO_GyroXYZ_s, s16y, 4);
CHECK_OFF(struct GYRO_GyroXYZ_s, s16z, 6);
CHECK_SIZE(GYRO_GyroXYZ_t, 8);
CHECK_OFF(GYRO_GyroXYZ_t, u8Devid, 0);
CHECK_OFF(GYRO_GyroXYZ_t, s16x, 2);
CHECK_OFF(GYRO_GyroXYZ_t, s16y, 4);
CHECK_OFF(GYRO_GyroXYZ_t, s16z, 6);
CHECK_SIZE(struct GYRO_AccelRange_s, 8);
CHECK_OFF(struct GYRO_AccelRange_s, u8Devid, 0);
CHECK_OFF(struct GYRO_AccelRange_s, eAccelRange, 4);
CHECK_SIZE(GYRO_AccelRange_t, 8);
CHECK_OFF(GYRO_AccelRange_t, u8Devid, 0);
CHECK_OFF(GYRO_AccelRange_t, eAccelRange, 4);
CHECK_SIZE(struct GYRO_AccelXYZ_s, 8);
CHECK_OFF(struct GYRO_AccelXYZ_s, u8Devid, 0);
CHECK_OFF(struct GYRO_AccelXYZ_s, s16x, 2);
CHECK_OFF(struct GYRO_AccelXYZ_s, s16y, 4);
CHECK_OFF(struct GYRO_AccelXYZ_s, s16z, 6);
CHECK_SIZE(GYRO_AccelXYZ_t, 8);
CHECK_OFF(GYRO_AccelXYZ_t, u8Devid, 0);
CHECK_OFF(GYRO_AccelXYZ_t, s16x, 2);
CHECK_OFF(GYRO_AccelXYZ_t, s16y, 4);
CHECK_OFF(GYRO_AccelXYZ_t, s16z, 6);
CHECK_SIZE(struct GYRO_ReadTemp_s, 4);
CHECK_OFF(struct GYRO_ReadTemp_s, u8Devid, 0);
CHECK_OFF(struct GYRO_ReadTemp_s, s16temp, 2);
CHECK_SIZE(GYRO_ReadTemp_t, 4);
CHECK_OFF(GYRO_ReadTemp_t, u8Devid, 0);
CHECK_OFF(GYRO_ReadTemp_t, s16temp, 2);
CHECK_SIZE(struct Gyro_EnableDev_s, 3);
CHECK_OFF(struct Gyro_EnableDev_s, u8Devid, 0);
CHECK_OFF(struct Gyro_EnableDev_s, bEnFifoMode, 1);
CHECK_OFF(struct Gyro_EnableDev_s, u8FifoModeType, 2);
CHECK_SIZE(Gyro_EnableDev_t, 3);
CHECK_OFF(Gyro_EnableDev_t, u8Devid, 0);
CHECK_OFF(Gyro_EnableDev_t, bEnFifoMode, 1);
CHECK_OFF(Gyro_EnableDev_t, u8FifoModeType, 2);
CHECK_SIZE(struct Gyro_ReadFifoData_s, 516);
CHECK_OFF(struct Gyro_ReadFifoData_s, u8DevId, 0);
CHECK_OFF(struct Gyro_ReadFifoData_s, u16FifoCnt, 2);
CHECK_OFF(struct Gyro_ReadFifoData_s, u8Data, 4);
CHECK_SIZE(Gyro_ReadFifoData_t, 516);
CHECK_OFF(Gyro_ReadFifoData_t, u8DevId, 0);
CHECK_OFF(Gyro_ReadFifoData_t, u16FifoCnt, 2);
CHECK_OFF(Gyro_ReadFifoData_t, u8Data, 4);
}
