#ifndef _MI_SYSCALL_H_
#define _MI_SYSCALL_H_

/*
 * Interface of the modules for older chips. The ioctl argument has no chip number, only the newest of them
 * (MI_SYSCALL_SOC) has one; MI_SYSCALL takes (request, arg) and (soc, request, arg).
 */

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

#ifdef MI_SYSCALL_SOC
#define MI_FD_TABLE_SIZE 41
#define MI_SYSCALL_SET_SOC(tr, soc) (tr).__soc = (soc)
#else
#define MI_FD_TABLE_SIZE 36
#define MI_SYSCALL_SET_SOC(tr, soc)
#endif

extern CamOsTsem_t g_mi_fd_semalock;
extern int         g_mi_fd_table[];
extern int         g_last_fd_index;

#define MI_DEVICE_OPEN_PATH "/dev/mi_" MI_MODULE_NAME
#define MI_DEVICE_SHOW_PATH "/dev/mi/" MI_MODULE_NAME

static mi_device_attr_t __attribute__((unused)) stDeviceAttr = {-1, -1};

#define MI_MODULE_DEFINE()                                                                                          \
    static int _MI_WRAPPER_DEVICE_Open()                                                                            \
    {                                                                                                               \
        int flags, tmpfd;                                                                                           \
        if (stDeviceAttr.midev_fd == -1 || stDeviceAttr.mipid != getpid())                                          \
        {                                                                                                           \
            CamOsTsemDown(&g_mi_fd_semalock);                                                                       \
            stDeviceAttr.midev_fd = open(MI_DEVICE_OPEN_PATH, O_RDWR);                                              \
            if (stDeviceAttr.midev_fd > 0)                                                                          \
            {                                                                                                       \
                if (g_last_fd_index >= 0 && stDeviceAttr.midev_fd < g_mi_fd_table[g_last_fd_index])                 \
                {                                                                                                   \
                    tmpfd = fcntl(stDeviceAttr.midev_fd, F_DUPFD, g_mi_fd_table[g_last_fd_index]);                  \
                    close(stDeviceAttr.midev_fd);                                                                   \
                    stDeviceAttr.midev_fd = tmpfd;                                                                  \
                }                                                                                                   \
                stDeviceAttr.midev_fd = stDeviceAttr.midev_fd < 0 ? -1 : stDeviceAttr.midev_fd;                     \
                if (stDeviceAttr.midev_fd > 0 && g_last_fd_index < MI_FD_TABLE_SIZE - 1)                            \
                {                                                                                                   \
                    g_last_fd_index++;                                                                              \
                    g_mi_fd_table[g_last_fd_index] = stDeviceAttr.midev_fd;                                         \
                }                                                                                                   \
                else                                                                                                \
                {                                                                                                   \
                    printf("[%s] failed to add fd to table, fd:%d, last_fd_index:%d \n", MI_MODULE_NAME,            \
                           stDeviceAttr.midev_fd, g_last_fd_index);                                                 \
                    assert(0);                                                                                      \
                }                                                                                                   \
            }                                                                                                       \
            stDeviceAttr.mipid = getpid();                                                                          \
            flags = fcntl(stDeviceAttr.midev_fd, F_GETFD);                                                          \
            flags |= FD_CLOEXEC;                                                                                    \
            fcntl(stDeviceAttr.midev_fd, F_SETFD, flags);                                                           \
            CamOsTsemUp(&g_mi_fd_semalock);                                                                         \
        }                                                                                                           \
        if (stDeviceAttr.midev_fd < 0)                                                                              \
        {                                                                                                           \
            printf("[%s] failed to open %s!(%s)\n", MI_MODULE_NAME, MI_DEVICE_SHOW_PATH, strerror(errno));          \
        }                                                                                                           \
        return stDeviceAttr.midev_fd;                                                                               \
    }

#define _MI_SYSCALL(request, tr)                                                                                    \
    ({                                                                                                              \
        int __rval;                                                                                                 \
        __rval = ioctl(_MI_WRAPPER_DEVICE_Open(), request, tr);                                                     \
        if (__rval == -1)                                                                                           \
        {                                                                                                           \
            printf("[%s] failed to ioctl 0x%08lx!(%s)\n", MI_MODULE_NAME, (unsigned long)(request), strerror(errno)); \
        }                                                                                                           \
        __rval;                                                                                                     \
    })

#ifdef MI_SYSCALL_SOC
#define MI_SYSCALL_TR struct { MI_U16 __soc; int __len; MI_U64 __ptr; }
#else
#define MI_SYSCALL_TR struct { int __len; MI_U64 __ptr; }
#endif

#define MI_SYSCALL_3(soc, request, arg)                                                                             \
    ({                                                                                                              \
        MI_SYSCALL_TR __tr;                                                                                         \
        MI_SYSCALL_SET_SOC(__tr, soc);                                                                              \
        __tr.__len = sizeof(*(arg));                                                                                \
        __tr.__ptr = (MI_U64)(long)(arg);                                                                           \
        _MI_SYSCALL(request, &__tr);                                                                                \
    })

#define MI_SYSCALL_2(request, arg) MI_SYSCALL_3(0, request, arg)
#define MI_SYSCALL_PICK(a, b, c, n, ...) n
#define MI_SYSCALL(...) MI_SYSCALL_PICK(__VA_ARGS__, MI_SYSCALL_3, MI_SYSCALL_2, )(__VA_ARGS__)

#define MI_SYSCALL_VOID(request) _MI_SYSCALL(request, NULL)

#define MI_SYSCALL_CLOSE()                                                                                          \
    ({                                                                                                              \
        int __rval = -1;                                                                                            \
        CamOsTsemDown(&g_mi_fd_semalock);                                                                           \
        if (stDeviceAttr.midev_fd < 0 || stDeviceAttr.mipid != getpid())                                            \
        {                                                                                                           \
            printf("[%s] failed to close %s, fd is Invalid !\n", MI_MODULE_NAME, MI_DEVICE_SHOW_PATH);              \
        }                                                                                                           \
        else                                                                                                        \
        {                                                                                                           \
            __rval = close(stDeviceAttr.midev_fd);                                                                  \
            if (__rval == 0)                                                                                        \
            {                                                                                                       \
                if (g_last_fd_index >= 0 && g_mi_fd_table[g_last_fd_index] == stDeviceAttr.midev_fd)                \
                {                                                                                                   \
                    g_mi_fd_table[g_last_fd_index--] = -1;                                                          \
                }                                                                                                   \
                stDeviceAttr.midev_fd = -1;                                                                         \
            }                                                                                                       \
            else if (__rval < 0)                                                                                    \
            {                                                                                                       \
                printf("[%s] failed to close %s!(%s)\n", MI_MODULE_NAME, MI_DEVICE_SHOW_PATH, strerror(errno));     \
            }                                                                                                       \
        }                                                                                                           \
        CamOsTsemUp(&g_mi_fd_semalock);                                                                             \
        __rval;                                                                                                     \
    })

#endif
