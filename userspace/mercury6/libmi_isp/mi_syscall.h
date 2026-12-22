#ifndef _MI_SYSCALL_H_
#define _MI_SYSCALL_H_

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

struct mi_device_attr_s
{
    int midev_fd;
    int mipid;
};

typedef struct mi_device_attr_s mi_device_attr_t;

int _MI_SYS_OpenDevFd(const char *pszDev, int *ps32Fd, int *ps32Pid);
int _MI_SYS_CloseDevFd(int *ps32Fd);

static mi_device_attr_t stDeviceAttr = {-1, -1};

#define MI_MODULE_DEFINE(name)                                                                          \
    static int _MI_WRAPPER_DEVICE_Open(void)                                                            \
    {                                                                                                   \
        if (stDeviceAttr.midev_fd == -1 || stDeviceAttr.mipid != getpid())                              \
            _MI_SYS_OpenDevFd("/dev/mi_" #name, &stDeviceAttr.midev_fd, &stDeviceAttr.mipid);           \
        if (stDeviceAttr.midev_fd < 0)                                                                  \
            printf("[%s] failed to open %s!(%s)\n", #name, "/dev/mi/" #name, strerror(errno));          \
        return stDeviceAttr.midev_fd;                                                                   \
    }

#define MI_SYSCALL_DEFINE(name, request, arg)                                                           \
    ({                                                                                                  \
        int __rval;                                                                                     \
        struct                                                                                          \
        {                                                                                               \
            int __len;                                                                                  \
            unsigned long long __ptr;                                                                   \
        } __tr;                                                                                         \
        __tr.__len = _IOC_SIZE(request);                                                                \
        __tr.__ptr = (long)(arg);                                                                       \
        __rval = ioctl(_MI_WRAPPER_DEVICE_Open(), request, &__tr);                                      \
        if (__rval == -1)                                                                               \
            printf("[%s] failed to ioctl 0x%08lx!(%s)\n", #name, (unsigned long)(request), strerror(errno)); \
        __rval;                                                                                         \
    })

#define MI_SYSCALL_CLOSE_DEFINE(name)                                                                   \
    ({                                                                                                  \
        int __rval;                                                                                     \
        if (stDeviceAttr.midev_fd < 0 || stDeviceAttr.mipid != getpid())                                \
        {                                                                                               \
            printf("[%s] failed to close %s, fd is Invalid !\n", #name, "/dev/mi/" #name);             \
            __rval = -1;                                                                                \
        }                                                                                               \
        else                                                                                            \
        {                                                                                               \
            __rval = _MI_SYS_CloseDevFd(&stDeviceAttr.midev_fd);                                                      \
            if (__rval < 0)                                                                        \
                printf("[%s] failed to close %s!(%s)\n", #name, "/dev/mi/" #name, strerror(errno));    \
        }                                                                                               \
        __rval;                                                                                         \
    })

#endif
