#ifndef _MI_SYSCALL_2019_H_
#define _MI_SYSCALL_2019_H_

#include "mi_syscall.h"

#define MI_VERSION_TEXT(version)   #version
#define MI_VERSION_STRING(version) MI_VERSION_TEXT(version)

static char  sstar_mi_so_version_string[] = MI_VERSION_STRING(SIGMASTAR_MODULE_VERSION);
static char *sstar_mi_api_version_string;

#undef MI_MODULE_DEFINE
#define MI_MODULE_DEFINE()                                                                                    \
    static int _MI_WRAPPER_DEVICE_Open(void)                                                                  \
    {                                                                                                         \
        static int fd = -1;                                                                                   \
        sstar_mi_api_version_string = sstar_mi_so_version_string;                                             \
        if (fd == -1)                                                                                         \
            fd = open(MI_DEVICE_OPEN_PATH, O_RDWR);                                                           \
        if (fd < 0)                                                                                           \
            printf("[%s] failed to open %s!(%s)\n", MI_MODULE_NAME, MI_DEVICE_SHOW_PATH, strerror(errno));    \
        return fd;                                                                                            \
    }

#endif
