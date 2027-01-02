#include <fcntl.h>
#include <unistd.h>

#include "cam_os_wrapper.h"
#include "gyro_demo.h"
#include "gyro_ioctl.h"
#include "mi_common_datatype.h"

#define GYRO_DEVICE_NAME "/dev/gyro_ioc"

const gyro_ioc_desc_t g_gyro_ioc_desc[E_GYRO_IOC_NUM] = {
    [E_GYRO_IOC_SET_SAMPLE_RATE] = {GYRO_IOC_CMD_SET_SAMPLE_RATE, "{GYRO_IOC_CMD_SET_SAMPLE_RATE}"},
    [E_GYRO_IOC_SET_GYRO_RANGE] = {GYRO_IOC_CMD_SET_GYRO_RANGE, "{GYRO_IOC_CMD_SET_GYRO_RANGE}"},
    [E_GYRO_IOC_SET_ACCEL_RANGE] = {GYRO_IOC_CMD_SET_ACCEL_RANGE, "{GYRO_IOC_CMD_SET_ACCEL_RANGE}"},
    [E_GYRO_IOC_SET_DEV_MODE] = {GYRO_IOC_CMD_SET_DEV_MODE, "{GYRO_IOC_CMD_SET_DEV_MODE}"},
    [E_GYRO_IOC_GET_SAMPLE_RATE] = {GYRO_IOC_CMD_GET_SAMPLE_RATE, "{GYRO_IOC_CMD_GET_SAMPLE_RATE}"},
    [E_GYRO_IOC_GET_GYRO_RANGE] = {GYRO_IOC_CMD_GET_GYRO_RANGE, "{GYRO_IOC_CMD_GET_GYRO_RANGE}"},
    [E_GYRO_IOC_GET_GYRO_SENSITIVITY] = {GYRO_IOC_CMD_GET_GYRO_SENSITIVITY, "{GYRO_IOC_CMD_GET_GYRO_SENSITIVITY}"},
    [E_GYRO_IOC_GET_ACCEL_RANGE] = {GYRO_IOC_CMD_GET_ACCEL_RANGE, "{GYRO_IOC_CMD_GET_ACCEL_RANGE}"},
    [E_GYRO_IOC_GET_ACCEL_SENSITIVITY] = {GYRO_IOC_CMD_GET_ACCEL_SENSITIVITY, "{GYRO_IOC_CMD_GET_ACCEL_SENSITIVITY}"},
    [E_GYRO_IOC_READ_FIFOCNT] = {GYRO_IOC_CMD_READ_FIFOCNT, "{GYRO_IOC_CMD_READ_FIFOCNT}"},
    [E_GYRO_IOC_READ_FIFODATA] = {GYRO_IOC_CMD_READ_FIFODATA, "{GYRO_IOC_CMD_READ_FIFODATA}"},
    [E_GYRO_IOC_READ_GYRO_XYZ] = {GYRO_IOC_CMD_READ_GYRO_XYZ, "{GYRO_IOC_CMD_READ_GYRO_XYZ}"},
    [E_GYRO_IOC_READ_ACCEL_XYZ] = {GYRO_IOC_CMD_READ_ACCEL_XYZ, "{GYRO_IOC_CMD_READ_ACCEL_XYZ}"},
    [E_GYRO_IOC_READ_TEMP] = {GYRO_IOC_CMD_READ_TEMP, "{GYRO_IOC_CMD_READ_TEMP}"},
    [E_GYRO_IOC_WHOAMI_VERIFY] = {GYRO_IOC_CMD_WHOAMI_VERIFY, "{GYRO_IOC_CMD_WHOAMI_VERIFY}"},
    [E_GYRO_IOC_RESET_FIFO] = {GYRO_IOC_CMD_RESET_FIFO, "{GYRO_IOC_CMD_RESET_FIFO}"},
};

int gyro_ioc_init(gyro_ioc_handle_t *p_handle)
{
    if (p_handle == NULL)
    {
        GYRO_LOG_ERR("parameter is illega\n");
        return -1;
    }

    p_handle->ioc_fd = open(GYRO_DEVICE_NAME "0", O_WRONLY);
    if (p_handle->ioc_fd == -1)
    {
        GYRO_LOG_ERR("fail to open %s device\n", GYRO_DEVICE_NAME);
        return -1;
    }
    p_handle->p_ioc_desc = g_gyro_ioc_desc;
    return 0;
}

int gyro_ioc_deinit(gyro_ioc_handle_t *p_handle)
{
    if (p_handle == NULL)
    {
        GYRO_LOG_ERR("parameter is illega\n");
        return -1;
    }
    if (p_handle->ioc_fd != 0)
    {
        close(p_handle->ioc_fd);
    }
    CamOsMemset(p_handle, 0, sizeof(*p_handle));
    return 0;
}
