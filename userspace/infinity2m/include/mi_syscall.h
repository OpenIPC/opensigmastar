#ifndef _MI_SYSCALL_H_
#define _MI_SYSCALL_H_

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#ifndef _IOC_SIZE
#define _IOC_SIZE(request) (((request) >> 16) & 0x3fff)
#endif

#define MI_VERSION_TEXT(version)   #version
#define MI_VERSION_STRING(version) MI_VERSION_TEXT(version)

static char  sstar_mi_so_version_string[] = MI_VERSION_STRING(SIGMASTAR_MODULE_VERSION);
static char *sstar_mi_api_version_string;

/* Defines the function that opens /dev/mi_<MI_MODULE_NAME> once and returns its descriptor. */
#define MI_MODULE_DEFINE()                                                                                    \
    static int _MI_WRAPPER_DEVICE_Open(void)                                                                  \
    {                                                                                                         \
        static int fd = -1;                                                                                   \
        sstar_mi_api_version_string = sstar_mi_so_version_string;                                             \
        if (fd == -1)                                                                                         \
            fd = open("/dev/mi_" MI_MODULE_NAME, O_RDWR);                                                     \
        if (fd < 0)                                                                                           \
            printf("[%s] failed to open %s!(%s)\n", MI_MODULE_NAME, "/dev/mi/" MI_MODULE_NAME, strerror(errno)); \
        return fd;                                                                                            \
    }

#define MI_SYSCALL_CHECK(request, rval)                                                                       \
    if ((rval) == -1)                                                                                         \
        printf("[%s] failed to ioctl 0x%08x!(%s)\n", MI_MODULE_NAME, (unsigned int)(request), strerror(errno))

#define MI_SYSCALL(request, arg)                                                                              \
    ({                                                                                                        \
        int __rval;                                                                                           \
        struct                                                                                                \
        {                                                                                                     \
            int                __len;                                                                         \
            unsigned long long __ptr;                                                                         \
        } __tr;                                                                                               \
        __tr.__len = _IOC_SIZE(request);                                                                      \
        __tr.__ptr = (long)(arg);                                                                             \
        __rval     = ioctl(_MI_WRAPPER_DEVICE_Open(), request, &__tr);                                        \
        MI_SYSCALL_CHECK(request, __rval);                                                                    \
        __rval;                                                                                               \
    })

#define MI_SYSCALL_VOID(request)                                                                              \
    ({                                                                                                        \
        int __rval;                                                                                           \
        __rval = ioctl(_MI_WRAPPER_DEVICE_Open(), request, NULL);                                             \
        MI_SYSCALL_CHECK(request, __rval);                                                                    \
        __rval;                                                                                               \
    })

#endif
