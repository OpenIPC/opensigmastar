#ifndef _LINUX_INIT_COMMON_COMMON_PRINT_H_
#define _LINUX_INIT_COMMON_COMMON_PRINT_H_

#include "mi_common_datatype.h"

MI_BOOL IS_PRINT_MATCH_sys(int level, const char *file, const char *func);

#define SYS_INIT_PRINT(level, head, line, fmt, args...)                         \
    do                                                                          \
    {                                                                           \
        if (IS_PRINT_MATCH_sys(level, __FILE__, __FUNCTION__))                  \
        {                                                                       \
            CamOsPrintf(head "%s[%d]: " fmt "\x1b[0m", __FUNCTION__, line, ##args); \
        }                                                                       \
    } while (0)

#define SYS_INIT_ERR(line, fmt, args...)  SYS_INIT_PRINT(1, "\x1b[1;31m[MI ERR ]: ", line, fmt, ##args)
#define SYS_INIT_WRN(line, fmt, args...)  SYS_INIT_PRINT(2, "\x1b[1;33m[MI WRN ]: ", line, fmt, ##args)
#define SYS_INIT_INFO(line, fmt, args...) SYS_INIT_PRINT(5, "\x1b[1;32m[MI INFO]:", line, fmt, ##args)

#endif
