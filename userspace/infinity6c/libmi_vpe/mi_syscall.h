#ifndef _MI_SYSCALL_H_
#define _MI_SYSCALL_H_

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "mi_common_datatype.h"

struct mi_device_attr_s
{
    int midev_fd;
    int mipid;
};

typedef struct mi_device_attr_s mi_device_attr_t;

#define MI_DEVICE_OPEN_PATH "/dev/mi_" MI_MODULE_NAME
#define MI_DEVICE_SHOW_PATH "/dev/mi/" MI_MODULE_NAME

static mi_device_attr_t stDeviceAttr = {-1, -1};

#define MI_MODULE_DEFINE()                                                                                           \
    static int _MI_WRAPPER_DEVICE_Open(void)                                                                         \
    {                                                                                                                \
        int flags;                                                                                                   \
        if (stDeviceAttr.midev_fd == -1 || stDeviceAttr.mipid != getpid())                                           \
        {                                                                                                            \
            stDeviceAttr.midev_fd = open(MI_DEVICE_OPEN_PATH, O_RDWR);                                               \
            stDeviceAttr.mipid = getpid();                                                                           \
            flags = fcntl(stDeviceAttr.midev_fd, F_GETFD);                                                           \
            flags |= FD_CLOEXEC;                                                                                     \
            fcntl(stDeviceAttr.midev_fd, F_SETFD, flags);                                                            \
        }                                                                                                            \
        if (stDeviceAttr.midev_fd < 0)                                                                               \
        {                                                                                                            \
            printf("[%s] failed to open %s!(%s)\n", MI_MODULE_NAME, MI_DEVICE_SHOW_PATH, strerror(errno));           \
        }                                                                                                            \
        return stDeviceAttr.midev_fd;                                                                                \
    }

#define MI_SYSCALL(request, arg)                                                                                     \
    ({                                                                                                               \
        struct                                                                                                       \
        {                                                                                                            \
            int    __len;                                                                                            \
            MI_U64 __ptr;                                                                                            \
        } __tr;                                                                                                      \
        int __rval;                                                                                                  \
        __tr.__len = sizeof(*(arg));                                                                                 \
        __tr.__ptr = (MI_U64)(long)(arg);                                                                            \
        __rval     = ioctl(_MI_WRAPPER_DEVICE_Open(), request, &__tr);                                               \
        if (__rval == -1)                                                                                            \
        {                                                                                                            \
            printf("[%s] failed to ioctl 0x%08x!(%s)\n", MI_MODULE_NAME, (unsigned int)(request), strerror(errno));  \
        }                                                                                                            \
        __rval;                                                                                                      \
    })

#define MI_SYSCALL_VOID(request)                                                                                     \
    ({                                                                                                               \
        int __rval;                                                                                                  \
        __rval = ioctl(_MI_WRAPPER_DEVICE_Open(), request, NULL);                                                    \
        if (__rval == -1)                                                                                            \
        {                                                                                                            \
            printf("[%s] failed to ioctl 0x%08x!(%s)\n", MI_MODULE_NAME, (unsigned int)(request), strerror(errno));  \
        }                                                                                                            \
        __rval;                                                                                                      \
    })

#define MI_SYSCALL_CLOSE()                                                                                           \
    ({                                                                                                               \
        int __rval = -1;                                                                                             \
        if (stDeviceAttr.midev_fd < 0 || stDeviceAttr.mipid != getpid())                                             \
        {                                                                                                            \
            printf("[%s] failed to close %s, fd is Invalid !\n", MI_MODULE_NAME, MI_DEVICE_SHOW_PATH);               \
        }                                                                                                            \
        else                                                                                                         \
        {                                                                                                            \
            __rval = close(stDeviceAttr.midev_fd);                                                                   \
            if (__rval == 0)                                                                                         \
            {                                                                                                        \
                stDeviceAttr.midev_fd = -1;                                                                          \
            }                                                                                                        \
            else if (__rval < 0)                                                                                     \
            {                                                                                                        \
                printf("[%s] failed to close %s!(%s)\n", MI_MODULE_NAME, MI_DEVICE_SHOW_PATH, strerror(errno));      \
            }                                                                                                        \
        }                                                                                                            \
        __rval;                                                                                                      \
    })

#endif
