#define MI_MODULE_NAME "iqserver"

#include <netdb.h>
#include <netinet/in.h>
#include <pthread.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <termios.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_sensor_datatype.h"
#include "mi_venc_datatype.h"
#include "mi_vif_datatype.h"
#include "mi_vpe_datatype.h"
#include "iqserver_cmd_handle.h"
#include "iqserver_type.h"
#include "mi_syscall.h"

MI_S32 mst_OpenUartDevice(char *dev)
{
    MI_S32 fd = -1;
    struct termios stUartSettings;

    if (dev == NULL)
    {
        return -1;
    }
    fd = open(dev, 2306);
    if (fd == -1)
    {
        printf("open %s device fail!\n", dev);
        return -1;
    }
    tcgetattr(fd, &stUartSettings);
    cfsetispeed(&stUartSettings, 4098);
    cfsetospeed(&stUartSettings, 4098);
    stUartSettings.c_cflag &= ~ 256;
    stUartSettings.c_cflag &= ~ 64;
    stUartSettings.c_cflag &= ~ 48;
    stUartSettings.c_cflag &= ~ 16;
    stUartSettings.c_cflag |= 48;
    stUartSettings.c_cflag &= ~ 0x80000000;
    stUartSettings.c_cflag |= 2176;
    stUartSettings.c_lflag &= ~ 3;
    stUartSettings.c_lflag &= ~ 120;
    stUartSettings.c_iflag &= ~ 7168;
    stUartSettings.c_iflag &= ~ 27;
    stUartSettings.c_iflag &= ~ 306;
    stUartSettings.c_oflag |= 1;
    stUartSettings.c_oflag &= ~ 12;
    stUartSettings.c_cc[6] = 0;
    stUartSettings.c_cc[5] = 0;
    if (tcsetattr(fd, 0, &stUartSettings) != 0)
    {
        puts("set uart setting fail");
        close(fd);
        return -1;
    }
    tcflush(fd, 0);
    return fd;
}

MI_S32 mst_UartSelect(MI_S32 fd, MI_U32 timeout)
{
    MI_S32 ret = -1;
    fd_set readfs;
    struct timeval tv;

    while (1)
    {
        tv.tv_sec = timeout;
        tv.tv_usec = 0;
        FD_ZERO(&readfs);
        FD_SET(fd, &readfs);
        ret = select(fd + 1, &readfs, 0, 0, &tv);
        if (ret >= 0 || (errno) != 4)
        {
            if (ret == MI_SUCCESS)
            {
                return ret;
            }
            if (FD_ISSET(fd, &readfs))
            {
                return ret;
            }
        }
    }
}

static MI_U32 getRetryTime(int data_len)
{
    int retry = 5;
    int time = 0;

    if (data_len <= 0)
    {
        return retry;
    }
    int time_ms = data_len / 11;
    int time_remain = data_len % 11;
    if (time_ms <= 0)
    {
        time = time_remain + 10;
    }
    else
    {
        time = time_ms + time_remain;
    }
    retry = time / 10;
    if ((time % 10) != 0)
    {
        retry++;
    }
    return retry;
}

MI_S32 mst_UartRead(MI_S32 fd, char *pRcvBuf, MI_U32 BufSize, MI_U32 RcvSize)
{
    MI_S32 ret = -1;
    MI_U32 TotalSize = 0;
    MI_U32 Received = 0;
    MI_U32 retry_time = 0;
    MI_U32 total_retry_time = 300;

    if (fd <= 0 || pRcvBuf == NULL || BufSize == 0)
    {
        return ret;
    }
    total_retry_time = getRetryTime(RcvSize);
    TotalSize = RcvSize >= BufSize ? BufSize : RcvSize;
    TotalSize = RcvSize == 0 ? BufSize : RcvSize;
    while (Received < TotalSize)
    {
        ret = read(fd, &pRcvBuf[Received], TotalSize - Received);
        if (ret == MI_SUCCESS)
        {
            if (total_retry_time <= (retry_time++))
            {
                break;
            }
            usleep(10000);
        }
        else
        {
            if (ret < 0)
            {
                if ((errno) == 11)
                {
                    if (total_retry_time <= (retry_time++))
                    {
                        break;
                    }
                    usleep(10000);
                    continue;
                }
                printf("read uart data error[%d]:%s\n", errno, strerror(errno));
                return Received;
            }
            Received = ret + Received;
        }
    }
    return Received;
}

MI_S32 mst_UartWrite(MI_S32 fd, char *SndBuf, MI_U32 Size)
{
    MI_S32 Sended = 0;
    MI_U32 TotalSize = Size;
    MI_U32 retry_time = 0;
    MI_U32 total_retry_time = 300;

    if (fd < 0 || SndBuf == NULL || Size == 0)
    {
        return 0;
    }
    total_retry_time = getRetryTime(Size);
    while (TotalSize != 0)
    {
        Sended = write(fd, SndBuf, TotalSize);
        if (Sended == 0)
        {
            if (total_retry_time <= (retry_time++))
            {
                break;
            }
            usleep(10000);
        }
        else
        {
            if (Sended < 0)
            {
                if ((errno) == 11 || (errno) == 11)
                {
                    if (total_retry_time <= (retry_time++))
                    {
                        break;
                    }
                    usleep(10000);
                    continue;
                }
                printf("write data error[%d]:%s\n", errno, strerror(errno));
                return -1;
            }
            SndBuf = &SndBuf[Sended];
            TotalSize -= Sended;
        }
    }
    return Size - TotalSize;
}

void mst_UartFdClose(MI_S32 fd)
{
    if (fd >= 0)
    {
        tcflush(fd, 0);
        close(fd);
        fd = -1;
    }
}
