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

static mi_device_attr_t stDeviceAttr = {-1, -1};

#define MI_MODULE_DEFINE()                                                                          \
    static inline int _MI_WRAPPER_DEVICE_Open(void)                                                 \
    {                                                                                               \
        if (stDeviceAttr.midev_fd == -1 || stDeviceAttr.mipid != getpid())                          \
        {                                                                                           \
            int flags;                                                                              \
            stDeviceAttr.midev_fd = open("/dev/mi_" MI_MODULE_NAME, O_RDWR);                        \
            stDeviceAttr.mipid    = getpid();                                                       \
            flags                 = fcntl(stDeviceAttr.midev_fd, F_GETFD);                          \
            fcntl(stDeviceAttr.midev_fd, F_SETFD, flags | FD_CLOEXEC);                              \
        }                                                                                           \
        if (stDeviceAttr.midev_fd < 0)                                                              \
            printf("[%s] failed to open %s!(%s)\n", MI_MODULE_NAME, "/dev/mi/" MI_MODULE_NAME, strerror(errno)); \
        return stDeviceAttr.midev_fd;                                                               \
    }

#ifdef MI_SYSCALL_IOCTL_FMT_INT
#define MI_SYSCALL_IOCTL_FAILED(request) \
    printf("[%s] failed to ioctl 0x%08x!(%s)\n", MI_MODULE_NAME, (unsigned int)(request), strerror(errno))
#else
#define MI_SYSCALL_IOCTL_FAILED(request) \
    printf("[%s] failed to ioctl 0x%08lx!(%s)\n", MI_MODULE_NAME, (unsigned long)(request), strerror(errno))
#endif

#define MI_SYSCALL(request, arg)                                                                    \
    ({                                                                                              \
        int __rval;                                                                                 \
        struct                                                                                      \
        {                                                                                           \
            int                    __len;                                                           \
            unsigned long long int __ptr;                                                           \
        } __tr;                                                                                     \
        __tr.__len = _IOC_SIZE(request);                                                            \
        __tr.__ptr = (long)(arg);                                                                   \
        __rval     = ioctl(_MI_WRAPPER_DEVICE_Open(), request, &__tr);                              \
        if (__rval == -1)                                                                           \
            MI_SYSCALL_IOCTL_FAILED(request);                                                       \
        __rval;                                                                                     \
    })

#define MI_SYSCALL_VOID(request)                                                                    \
    ({                                                                                              \
        int __rval;                                                                                 \
        __rval = ioctl(_MI_WRAPPER_DEVICE_Open(), request, NULL);                                   \
        if (__rval == -1)                                                                           \
            MI_SYSCALL_IOCTL_FAILED(request);                                                       \
        __rval;                                                                                     \
    })

#define MI_SYSCALL_CLOSE()                                                                          \
    ({                                                                                              \
        int __rval;                                                                                 \
        if (stDeviceAttr.midev_fd >= 0 && stDeviceAttr.mipid == getpid())                           \
        {                                                                                           \
            __rval = close(stDeviceAttr.midev_fd);                                                  \
            if (__rval == 0)                                                                        \
                stDeviceAttr.midev_fd = -1;                                                         \
            else if (__rval < 0)                                                                    \
                printf("[%s] failed to close %s!(%s)\n", MI_MODULE_NAME, "/dev/mi/" MI_MODULE_NAME, strerror(errno)); \
        }                                                                                           \
        else                                                                                        \
        {                                                                                           \
            __rval = -1;                                                                            \
            printf("[%s] failed to close %s, fd is Invalid !\n", MI_MODULE_NAME, "/dev/mi/" MI_MODULE_NAME); \
        }                                                                                           \
        __rval;                                                                                     \
    })

#endif
