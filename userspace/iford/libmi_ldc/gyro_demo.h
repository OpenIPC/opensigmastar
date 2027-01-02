#ifndef _GYRO_DEMO_H_
#define _GYRO_DEMO_H_

typedef enum
{
    E_GYRO_IOC_SET_SAMPLE_RATE,
    E_GYRO_IOC_SET_GYRO_RANGE,
    E_GYRO_IOC_SET_ACCEL_RANGE,
    E_GYRO_IOC_SET_DEV_MODE,
    E_GYRO_IOC_GET_SAMPLE_RATE,
    E_GYRO_IOC_GET_GYRO_RANGE,
    E_GYRO_IOC_GET_GYRO_SENSITIVITY,
    E_GYRO_IOC_GET_ACCEL_RANGE,
    E_GYRO_IOC_GET_ACCEL_SENSITIVITY,
    E_GYRO_IOC_READ_FIFOCNT,
    E_GYRO_IOC_READ_FIFODATA,
    E_GYRO_IOC_READ_GYRO_XYZ,
    E_GYRO_IOC_READ_ACCEL_XYZ,
    E_GYRO_IOC_READ_TEMP,
    E_GYRO_IOC_WHOAMI_VERIFY,
    E_GYRO_IOC_RESET_FIFO,
    E_GYRO_IOC_NUM,
} gyro_ioc_cmd_e;

struct gyro_ioc_desc_s
{
    unsigned int ioc_num;
    char name[128];
};

typedef struct gyro_ioc_desc_s gyro_ioc_desc_t;

struct gyro_ioc_handle_s
{
    int ioc_fd;
    const gyro_ioc_desc_t *p_ioc_desc;
};

typedef struct gyro_ioc_handle_s gyro_ioc_handle_t;

extern const gyro_ioc_desc_t g_gyro_ioc_desc[E_GYRO_IOC_NUM];

int gyro_ioc_init(gyro_ioc_handle_t *p_handle);

int gyro_ioc_deinit(gyro_ioc_handle_t *p_handle);

#define GYRO_LOG_ERR(fmt, args...) \
    CamOsPrintf("[GYRO IOC]" ASCII_COLOR_RED "[LOG_ERR]: %s[%d]: " fmt ASCII_COLOR_END, __FUNCTION__, __LINE__, ##args)

#define GYRO_IOC_CALL(p_handle, cmd, arg)                                                       \
    ({                                                                                          \
        int ret = ioctl((p_handle)->ioc_fd, (p_handle)->p_ioc_desc[cmd].ioc_num, arg);          \
        if (ret != 0)                                                                           \
        {                                                                                       \
            GYRO_LOG_ERR("%s fail, ret:%d\n", (p_handle)->p_ioc_desc[cmd].name, ret);           \
        }                                                                                       \
        ret;                                                                                    \
    })

#endif
