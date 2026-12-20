#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <sys/select.h>
#include <sys/time.h>
#include "mi_common_datatype.h"
#include "iqserver_uart_func.h"

MI_S32 mst_OpenUartDevice(char *dev);
MI_S32 mst_UartSelect(MI_S32 fd, MI_U32 timeout);
static inline MI_U32 getRetryTime(int data_len);
MI_S32 mst_UartRead(MI_S32 fd, char *pRcvBuf, MI_U32 BufSize, MI_U32 RcvSize);
MI_S32 mst_UartWrite(MI_S32 fd, char *SndBuf, MI_U32 Size);
void mst_UartFdClose(MI_S32 fd);

MI_S32 mst_OpenUartDevice(char *dev)
{
    MI_S32 fd = -1;
    struct termios stUartSettings;

    if (NULL == dev)
    {
        return -1;
    }

    fd = open(dev, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (-1 == fd)
    {
        printf("open %s device fail!\n", dev);
        return fd;
    }

    tcgetattr(fd, &stUartSettings);

    cfsetispeed(&stUartSettings, B115200);
    cfsetospeed(&stUartSettings, B115200);

    stUartSettings.c_cflag |= CLOCAL | CREAD;
    stUartSettings.c_cflag &= ~CRTSCTS;
    stUartSettings.c_cflag &= ~CSIZE;
    stUartSettings.c_cflag |= CS8;
    stUartSettings.c_cflag &= ~PARENB;
    stUartSettings.c_cflag &= ~CSTOPB;

    stUartSettings.c_lflag &= ~(ICANON | ECHO | ECHOE | ECHOK | ECHONL | ISIG);

    stUartSettings.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | INPCK | ISTRIP | ICRNL | IXON | IXOFF | IXANY);

    stUartSettings.c_oflag |= OPOST;
    stUartSettings.c_oflag &= ~(ONLCR | OCRNL);

    stUartSettings.c_cc[VTIME] = 0;
    stUartSettings.c_cc[VMIN] = 0;

    if (tcsetattr(fd, TCSANOW, &stUartSettings) != 0)
    {
        printf("set uart setting fail\n");
        close(fd);
        return -1;
    }

    tcflush(fd, TCIFLUSH);

    return fd;
}

MI_S32 mst_UartSelect(MI_S32 fd, MI_U32 timeout)
{
    MI_S32 ret = 0;
    fd_set readfs;
    struct timeval tv;

    while (1)
    {
        tv.tv_sec = timeout;
        tv.tv_usec = 0;
        FD_ZERO(&readfs);
        FD_SET(fd, &readfs);

        ret = select(fd + 1, &readfs, NULL, NULL, &tv);
        if (ret < 0 && EINTR == errno)
        {
            continue;
        }
        else if (0 == ret)
        {
            break;
        }

        if (FD_ISSET(fd, &readfs))
        {
            break;
        }
    }

    return ret;
}

static inline MI_U32 getRetryTime(int data_len)
{
    int retry = 0;
    int time = 0;

    if (data_len <= 0)
    {
        retry = 5;
    }
    else
    {
        int time_ms = data_len / 11;
        int time_remain = data_len % 11;
        if (data_len <= 10)
        {
            time = time_remain + 10;
        }
        else
        {
            time = time_ms + time_remain;
        }

        retry = time / 10;
        if (time % 10)
        {
            retry++;
        }
    }

    return retry;
}

MI_S32 mst_UartRead(MI_S32 fd, char *pRcvBuf, MI_U32 BufSize, MI_U32 RcvSize)
{
    MI_S32 ret = 0;
    MI_U32 TotalSize = 0;
    MI_U32 Received = 0;
    MI_U32 retry_time = 0;
    MI_U32 total_retry_time = 0;

    if (fd <= 0 || NULL == pRcvBuf || 0 == BufSize)
    {
        return -1;
    }

    total_retry_time = getRetryTime(RcvSize);

    TotalSize = (0 == RcvSize) ? BufSize : RcvSize;

    while (Received < TotalSize)
    {
        ret = read(fd, pRcvBuf + Received, TotalSize - Received);
        if (0 == ret)
        {
            if (retry_time++ >= total_retry_time)
            {
                break;
            }
            usleep(10 * 1000);
            continue;
        }
        else if (ret < 0)
        {
            if (EAGAIN == errno)
            {
                if (retry_time++ >= total_retry_time)
                {
                    break;
                }
                usleep(10 * 1000);
                continue;
            }
            else
            {
                printf("read uart data error[%d]:%s\n", errno, strerror(errno));
                return Received;
            }
        }

        Received += ret;
    }

    return Received;
}

MI_S32 mst_UartWrite(MI_S32 fd, char *SndBuf, MI_U32 Size)
{
    MI_S32 Sended = 0;
    MI_U32 TotalSize = 0;
    MI_U32 retry_time = 0;
    MI_U32 total_retry_time = 0;

    if (fd < 0 || NULL == SndBuf || 0 == Size)
    {
        return 0;
    }

    total_retry_time = getRetryTime(Size);
    TotalSize = Size;

    while (TotalSize > 0)
    {
        Sended = write(fd, SndBuf, TotalSize);
        if (0 == Sended)
        {
            if (retry_time++ >= total_retry_time)
            {
                break;
            }
            usleep(10 * 1000);
            continue;
        }
        else if (Sended < 0)
        {
            if (EAGAIN == errno)
            {
                if (retry_time++ >= total_retry_time)
                {
                    break;
                }
                usleep(10 * 1000);
                continue;
            }
            else
            {
                printf("write data error[%d]:%s\n", errno, strerror(errno));
                return -1;
            }
        }

        TotalSize -= Sended;
        SndBuf += Sended;
    }

    return Size - TotalSize;
}

void mst_UartFdClose(MI_S32 fd)
{
    if (fd >= 0)
    {
        tcflush(fd, TCIFLUSH);
        close(fd);
    }
}
