#ifndef _MI_PRINT_H_
#define _MI_PRINT_H_

#include <stdio.h>

#include "mi_common_datatype.h"

MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(const char *name);

#define MI_PRINT_DBG(level, line, head, fmt, args...)                                                         \
    do                                                                                                        \
    {                                                                                                         \
        if (_MI_PRINT_GetDebugLevel(MI_MODULE_NAME) >= level)                                                 \
        {                                                                                                     \
            printf(head, __FUNCTION__, line);                                                                 \
            printf(fmt, ##args);                                                                              \
            printf("\033[0m");                                                                                \
        }                                                                                                     \
    } while (0)

#define DBG_ERR(line, fmt, args...)  MI_PRINT_DBG(MI_DBG_ERR, line, "\033[1;31m[MI ERR ]: %s[%d]: ", fmt, ##args)
#define DBG_WRN(line, fmt, args...)  MI_PRINT_DBG(MI_DBG_WRN, line, "\033[1;33m[MI WRN ]: %s[%d]: ", fmt, ##args)
#define DBG_INFO(line, fmt, args...) MI_PRINT_DBG(MI_DBG_INFO, line, "\033[1;32m[MI INFO]:%s[%d]: ", fmt, ##args)

#define MI_ASSERT(file, line, cond)                                              \
    do                                                                           \
    {                                                                            \
        if (!(cond))                                                             \
        {                                                                        \
            printf("ASSERT FAIL: %s %s %d\n", file, __FUNCTION__, line);         \
            *(volatile MI_U32 *)0 = 0;                                           \
        }                                                                        \
    } while (0)

#endif
