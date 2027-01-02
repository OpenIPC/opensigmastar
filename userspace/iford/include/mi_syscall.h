#ifndef _MI_SYSCALL_H_
#define _MI_SYSCALL_H_

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

typedef struct mi_device_attr_s
{
    int midev_fd;
    int mipid;
} mi_device_attr_t;

#define MI_SOC_ID(id) ((id) >> 16)

#define MI_FD_TABLE_SIZE 46

extern CamOsTsem_t g_mi_fd_semalock;
extern int         g_mi_fd_table[MI_FD_TABLE_SIZE];
extern int         g_last_fd_index;

MI_S32 MI_COMMON_CheckDevNum(const char *au8ModuleName);

#define MI_DEVICE_NAME "mi_" MI_MODULE_NAME
#define MI_DEVICE_PATH "/dev/" MI_DEVICE_NAME

static mi_device_attr_t stDeviceAttr = {-1, -1};

#define MI_MODULE_DEFINE()                                                                                              \
    static int _MI_WRAPPER_DEVICE_Open(MI_BOOL bGetPid)                                                                 \
    {                                                                                                                   \
        int flags, tmpfd;                                                                                               \
        if (stDeviceAttr.midev_fd == -1 || (bGetPid && stDeviceAttr.mipid != getpid()))                                 \
        {                                                                                                               \
            CamOsTsemDown(&g_mi_fd_semalock);                                                                           \
            if (stDeviceAttr.midev_fd == -1 || (bGetPid && stDeviceAttr.mipid != getpid()))                             \
            {                                                                                                           \
                if (MI_COMMON_CheckDevNum(MI_DEVICE_NAME) < 0)                                                          \
                {                                                                                                       \
                    printf("[%s] the device number check fail\n", MI_MODULE_NAME);                                      \
                    assert(0);                                                                                          \
                }                                                                                                       \
                stDeviceAttr.midev_fd = open(MI_DEVICE_PATH, O_RDWR);                                                   \
                if (stDeviceAttr.midev_fd > 0)                                                                          \
                {                                                                                                       \
                    tmpfd = stDeviceAttr.midev_fd;                                                                      \
                    if (g_last_fd_index >= 0 && tmpfd < g_mi_fd_table[g_last_fd_index])                                 \
                    {                                                                                                   \
                        tmpfd = fcntl(stDeviceAttr.midev_fd, F_DUPFD, g_mi_fd_table[g_last_fd_index]);                  \
                        close(stDeviceAttr.midev_fd);                                                                   \
                    }                                                                                                   \
                    stDeviceAttr.midev_fd = tmpfd < 0 ? -1 : tmpfd;                                                     \
                    if (tmpfd > 0 && g_last_fd_index < MI_FD_TABLE_SIZE - 1)                                            \
                    {                                                                                                   \
                        g_mi_fd_table[++g_last_fd_index] = tmpfd;                                                       \
                    }                                                                                                   \
                    else                                                                                                \
                    {                                                                                                   \
                        printf("[%s] failed to add fd to table, fd:%d, last_fd_index:%d \n", MI_MODULE_NAME, tmpfd,     \
                               g_last_fd_index);                                                                        \
                        assert(0);                                                                                      \
                    }                                                                                                   \
                }                                                                                                       \
                stDeviceAttr.mipid = getpid();                                                                          \
                flags = fcntl(stDeviceAttr.midev_fd, F_GETFD);                                                          \
                fcntl(stDeviceAttr.midev_fd, F_SETFD, flags | FD_CLOEXEC);                                              \
            }                                                                                                           \
            CamOsTsemUp(&g_mi_fd_semalock);                                                                             \
        }                                                                                                               \
        if (stDeviceAttr.midev_fd < 0)                                                                                  \
        {                                                                                                               \
            printf("[%s] failed to open %s!(%s)\n", MI_MODULE_NAME, MI_DEVICE_PATH, strerror(errno));                   \
        }                                                                                                               \
        return stDeviceAttr.midev_fd;                                                                                   \
    }

#define _MI_SYSCALL(request, tr)                                                                                        \
    ({                                                                                                                  \
        int __rval = ioctl(_MI_WRAPPER_DEVICE_Open(TRUE), request, tr);                                                 \
        if (__rval == -1)                                                                                               \
        {                                                                                                               \
            printf("[%s] failed to ioctl 0x%08lx!(%s)\n", MI_MODULE_NAME, (unsigned long)(request), strerror(errno));   \
        }                                                                                                               \
        __rval;                                                                                                         \
    })

#define MI_SYSCALL(soc, request, arg)                                                                                   \
    ({                                                                                                                  \
        struct                                                                                                          \
        {                                                                                                               \
            MI_U16 __soc;                                                                                               \
            int    __len;                                                                                               \
            MI_U64 __ptr;                                                                                               \
        } __tr;                                                                                                         \
        __tr.__soc = (soc);                                                                                             \
        __tr.__len = sizeof(*(arg));                                                                                    \
        __tr.__ptr = (MI_U64)(unsigned long)(arg);                                                                      \
        _MI_SYSCALL(request, &__tr);                                                                                    \
    })

#define MI_SYSCALL_VOID(request) _MI_SYSCALL(request, NULL)

#define MI_SYSCALL_CLOSE()                                                                                              \
    ({                                                                                                                  \
        int __rval;                                                                                                     \
        CamOsTsemDown(&g_mi_fd_semalock);                                                                               \
        if (stDeviceAttr.midev_fd < 0 || stDeviceAttr.mipid != getpid())                                                \
        {                                                                                                               \
            __rval = -1;                                                                                                \
            printf("[%s] failed to close %s, fd is Invalid !\n", MI_MODULE_NAME, MI_DEVICE_PATH);                       \
        }                                                                                                               \
        else                                                                                                            \
        {                                                                                                               \
            __rval = close(stDeviceAttr.midev_fd);                                                                      \
            if (__rval == 0)                                                                                            \
            {                                                                                                           \
                if (g_last_fd_index >= 0 && g_mi_fd_table[g_last_fd_index] == stDeviceAttr.midev_fd)                    \
                {                                                                                                       \
                    g_mi_fd_table[g_last_fd_index--] = -1;                                                              \
                }                                                                                                       \
                stDeviceAttr.midev_fd = -1;                                                                             \
            }                                                                                                           \
            else if (__rval < 0)                                                                                        \
            {                                                                                                           \
                printf("[%s] failed to close %s!(%s)\n", MI_MODULE_NAME, MI_DEVICE_PATH, strerror(errno));              \
            }                                                                                                           \
        }                                                                                                               \
        CamOsTsemUp(&g_mi_fd_semalock);                                                                                 \
        __rval;                                                                                                         \
    })

#endif
