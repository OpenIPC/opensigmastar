#ifndef _MI_PRINT_H_
#define _MI_PRINT_H_

#include <stdio.h>
#include "mi_common_datatype.h"

#define ASCII_COLOR_RED "\033[1;31m"
#define ASCII_COLOR_GREEN "\033[1;32m"
#define ASCII_COLOR_END "\033[0m"

MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(const char *name);

#define DBG_INFO(line, fmt, args...) \
    do \
    { \
        if (_MI_PRINT_GetDebugLevel(MI_MODULE_NAME) >= MI_DBG_INFO) \
        { \
            printf(ASCII_COLOR_GREEN "[MI INFO]:%s[%d]: ", __FUNCTION__, line); \
            printf(fmt, ##args); \
            printf(ASCII_COLOR_END); \
        } \
    } while (0)

#define DBG_ERR(line, fmt, args...) \
    do \
    { \
        if (_MI_PRINT_GetDebugLevel(MI_MODULE_NAME) >= MI_DBG_ERR) \
        { \
            printf(ASCII_COLOR_RED "[MI ERR ]: %s[%d]: ", __FUNCTION__, line); \
            printf(fmt, ##args); \
            printf(ASCII_COLOR_END); \
        } \
    } while (0)

#endif
