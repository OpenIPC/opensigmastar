#ifndef _MI_SYSCALL_H_
#define _MI_SYSCALL_H_

#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "mi_common_datatype.h"

#define MI_DEVICE_OPEN_PATH "/dev/mi_" MI_MODULE_NAME
#define MI_DEVICE_SHOW_PATH "/dev/mi/" MI_MODULE_NAME

#define MI_SYSCALL(request, arg)                                                                          \
    ({                                                                                                    \
        struct                                                                                            \
        {                                                                                                 \
            int __len;                                                                                    \
            unsigned long long __ptr;                                                                     \
        } __tr;                                                                                           \
        int __rval;                                                                                       \
        __tr.__len = _IOC_SIZE(request);                                                                  \
        __tr.__ptr = (long)(arg);                                                                         \
        __rval     = ioctl(_MI_WRAPPER_DEVICE_Open(), request, &__tr);                                    \
        if (__rval == -1)                                                                                 \
        {                                                                                                 \
            printf("[%s] failed to ioctl 0x%08lx!(%s)\n", MI_MODULE_NAME,             \
                   (unsigned long)(request), strerror(errno));                                            \
        }                                                                                                 \
        __rval;                                                                                           \
    })

#define MI_SYSCALL_CLOSE()                                                                                \
    ({                                                                                                    \
        int __rval;                                                                                       \
        if (stDeviceAttr.midev_fd < 0 || stDeviceAttr.mipid != getpid())                                  \
        {                                                                                                 \
            __rval = -1;                                                                                  \
            printf("[%s] failed to close %s, fd is Invalid !\n", MI_MODULE_NAME, MI_DEVICE_SHOW_PATH);    \
        }                                                                                                 \
        else                                                                                              \
        {                                                                                                 \
            __rval = close(stDeviceAttr.midev_fd);                                                        \
            if (__rval == 0)                                                                              \
                stDeviceAttr.midev_fd = -1;                                                               \
            else if (__rval < 0)                                                                          \
                printf("[%s] failed to close %s!(%s)\n", MI_MODULE_NAME, MI_DEVICE_SHOW_PATH, strerror(errno)); \
        }                                                                                                 \
        __rval;                                                                                           \
    })

typedef struct mi_device_attr_s
{
    int midev_fd;
    int mipid;
} mi_device_attr_t;

static mi_device_attr_t stDeviceAttr = {-1, -1};

#endif
