#ifndef _GYRO_IOCTL_H_
#define _GYRO_IOCTL_H_

#include <linux/types.h>
#include <sys/ioctl.h>

#include "gyro.h"

struct gyro_arg_dev_mode_s
{
    struct gyro_arg_dev_mode dev_mode;
    struct gyro_arg_fifo_info fifo_info;
};

typedef struct gyro_arg_dev_mode_s gyro_arg_dev_mode_info_t;

struct gyro_fifo_data_info_s
{
    __u8 *pfifo_data;
    __u16 data_cnt;
};

typedef struct gyro_fifo_data_info_s gyro_fifo_data_info_t;

/* The sizes are those of a pointer to the argument */
#define GYRO_IOC_CMD_SET_SAMPLE_RATE            _IOW('G', 0, __u32)
#define GYRO_IOC_CMD_SET_GYRO_RANGE             _IOW('G', 1, __u32)
#define GYRO_IOC_CMD_SET_ACCEL_RANGE            _IOW('G', 2, __u32)
#define GYRO_IOC_CMD_SET_DEV_MODE               _IOWR('G', 3, __u32)
#define GYRO_IOC_CMD_GET_SAMPLE_RATE            _IOWR('G', 4, __u32)
#define GYRO_IOC_CMD_GET_GYRO_RANGE             _IOR('G', 5, __u32)
#define GYRO_IOC_CMD_GET_GYRO_SENSITIVITY       _IOR('G', 6, __u32)
#define GYRO_IOC_CMD_GET_ACCEL_RANGE            _IOR('G', 7, __u32)
#define GYRO_IOC_CMD_GET_ACCEL_SENSITIVITY      _IOR('G', 8, __u32)
#define GYRO_IOC_CMD_READ_FIFOCNT               _IOR('G', 9, __u32)
#define GYRO_IOC_CMD_READ_FIFODATA              _IOWR('G', 10, __u32)
#define GYRO_IOC_CMD_READ_GYRO_XYZ              _IOR('G', 11, __u32)
#define GYRO_IOC_CMD_READ_ACCEL_XYZ             _IOR('G', 12, __u32)
#define GYRO_IOC_CMD_READ_TEMP                  _IOR('G', 13, __u32)
#define GYRO_IOC_CMD_WHOAMI_VERIFY              _IOR('G', 14, __u32)
#define GYRO_IOC_CMD_RESET_FIFO                 _IOR('G', 15, __u32)

#endif
