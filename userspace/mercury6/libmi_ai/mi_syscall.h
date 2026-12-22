#ifndef _MI_SYSCALL_H_
#define _MI_SYSCALL_H_

#include <pthread.h>
#include "mi_common_datatype.h"

#define MI_SYSCALL_MODULE_NAME MACRO_TO_STRING(EXTRA_MODULE_NAME)
#define MI_SYSCALL_DEVICE_PATH "/dev/mi_" MI_SYSCALL_MODULE_NAME
#define MI_SYSCALL_DEVICE_NAME "/dev/mi/" MI_SYSCALL_MODULE_NAME

struct mi_device_attr_s
{
    int midev_fd;
    int mipid;
};

typedef struct mi_device_attr_s mi_device_attr_t;

static mi_device_attr_t stDeviceAttr = {-1, -1};
static pthread_mutex_t stDeviceLock  = PTHREAD_MUTEX_INITIALIZER;

#define MI_MODULE_DEFINE()                                                                                   \
    static inline int _MI_WRAPPER_DEVICE_Open(void)                                                          \
    {                                                                                                        \
        if (stDeviceAttr.midev_fd == -1 || stDeviceAttr.mipid != getpid())                                   \
        {                                                                                                    \
            pthread_mutex_lock(&stDeviceLock);                                                               \
            if (stDeviceAttr.midev_fd == -1 || stDeviceAttr.mipid != getpid())                               \
            {                                                                                                \
                stDeviceAttr.midev_fd = open(MI_SYSCALL_DEVICE_PATH, O_RDWR | O_CLOEXEC);                    \
                stDeviceAttr.mipid    = getpid();                                                            \
            }                                                                                                \
            pthread_mutex_unlock(&stDeviceLock);                                                             \
        }                                                                                                    \
        if (stDeviceAttr.midev_fd < 0)                                                                       \
        {                                                                                                    \
            printf("[%s] failed to open %s!(%s)\n", MI_SYSCALL_MODULE_NAME, MI_SYSCALL_DEVICE_NAME,          \
                   strerror(errno));                                                                         \
        }                                                                                                    \
        return stDeviceAttr.midev_fd;                                                                        \
    }

#define MI_SYSCALL(request, arg)                                                                             \
    ({                                                                                                       \
        int __rval;                                                                                          \
        struct                                                                                               \
        {                                                                                                    \
            int __len;                                                                                       \
            unsigned long long __ptr;                                                                        \
        } __tr;                                                                                              \
        __tr.__len = sizeof(*(arg));                                                                         \
        __tr.__ptr = (long)(arg);                                                                            \
        __rval     = ioctl(_MI_WRAPPER_DEVICE_Open(), request, &__tr);                                       \
        if (__rval == -1)                                                                                    \
        {                                                                                                    \
            printf("[%s] failed to ioctl 0x%08lx!(%s)\n", MI_SYSCALL_MODULE_NAME, (unsigned long)(request),  \
                   strerror(errno));                                                                         \
        }                                                                                                    \
        __rval;                                                                                              \
    })

#define MI_SYSCALL_VOID(request)                                                                             \
    ({                                                                                                       \
        int __rval;                                                                                          \
        struct                                                                                               \
        {                                                                                                    \
            int __len;                                                                                       \
            unsigned long long __ptr;                                                                        \
        } __tr;                                                                                              \
        __tr.__len = 0;                                                                                      \
        __tr.__ptr = 0;                                                                                      \
        __rval     = ioctl(_MI_WRAPPER_DEVICE_Open(), request, &__tr);                                       \
        if (__rval == -1)                                                                                    \
        {                                                                                                    \
            printf("[%s] failed to ioctl 0x%08lx!(%s)\n", MI_SYSCALL_MODULE_NAME, (unsigned long)(request),  \
                   strerror(errno));                                                                         \
        }                                                                                                    \
        __rval;                                                                                              \
    })

#define MI_SYSCALL_CLOSE()                                                                                   \
    ({                                                                                                       \
        int __rval;                                                                                          \
        pthread_mutex_lock(&stDeviceLock);                                                                   \
        if (stDeviceAttr.midev_fd < 0 || stDeviceAttr.mipid != getpid())                                     \
        {                                                                                                    \
            printf("[%s] failed to close %s, fd is Invalid !\n", MI_SYSCALL_MODULE_NAME,                     \
                   MI_SYSCALL_DEVICE_NAME);                                                                  \
            __rval = -1;                                                                                     \
        }                                                                                                    \
        else                                                                                                 \
        {                                                                                                    \
            __rval = close(stDeviceAttr.midev_fd);                                                           \
            if (__rval == 0)                                                                                 \
            {                                                                                                \
                stDeviceAttr.midev_fd = -1;                                                                  \
            }                                                                                                \
            else if (__rval < 0)                                                                             \
            {                                                                                                \
                printf("[%s] failed to close %s!(%s)\n", MI_SYSCALL_MODULE_NAME, MI_SYSCALL_DEVICE_NAME,     \
                       strerror(errno));                                                                     \
            }                                                                                                \
        }                                                                                                    \
        pthread_mutex_unlock(&stDeviceLock);                                                                 \
        __rval;                                                                                              \
    })

#endif
