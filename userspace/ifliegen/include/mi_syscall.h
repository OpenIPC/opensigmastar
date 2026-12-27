#ifndef _MI_SYSCALL_H_
#define _MI_SYSCALL_H_

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_device_attr.h"

#define MI_SOC_ID(id) ((id) >> 16)
#define MI_CACHE_ALIGN(size)                                                                      \
    (((size)-1 + CamOsGetCacheLineSize()) / CamOsGetCacheLineSize() * CamOsGetCacheLineSize())

extern mi_device_attr_t stDeviceAttr __asm__("stDeviceAttr" MI_MODULE_NAME);

#define MI_MODULE_DEFINE() mi_device_attr_t stDeviceAttr = {-1, -1, -1, MI_DBG_WRN, 0, MI_MODULE_NAME};

#define _MI_SYSCALL(request, tr)                                                                                      \
    ({                                                                                                                \
        int __rval = ioctl(_MI_WRAPPER_DEVICE_Open(&stDeviceAttr), request, tr);                                      \
        if (__rval == -1)                                                                                             \
        {                                                                                                             \
            printf("[%s] failed to ioctl 0x%08lx!(%s)\n", MI_MODULE_NAME, (unsigned long)(request), strerror(errno)); \
        }                                                                                                             \
        __rval;                                                                                                       \
    })

#define MI_SYSCALL(soc, request, arg)               \
    ({                                              \
        struct                                      \
        {                                           \
            MI_U16 __soc;                           \
            int    __len;                           \
            MI_U64 __ptr;                           \
        } __tr;                                     \
        __tr.__soc = (soc);                         \
        __tr.__len = sizeof(*(arg));                \
        __tr.__ptr = (MI_U64)(unsigned long)(arg);  \
        _MI_SYSCALL(request, &__tr);                \
    })

#define MI_SYSCALL_VOID(request) _MI_SYSCALL(request, NULL)

#define MI_SYSCALL_CLOSE() _MI_WRAPPER_DEVICE_Close(&stDeviceAttr)

#endif
