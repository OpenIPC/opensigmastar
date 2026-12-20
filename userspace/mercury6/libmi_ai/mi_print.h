#ifndef _MI_PRINT_H_
#define _MI_PRINT_H_

#include "mi_common_datatype.h"

MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(const char *name);

#define MI_PRINT_MODULE_NAME MACRO_TO_STRING(EXTRA_MODULE_NAME)

#define DBG_ERR(line, fmt, args...)                                                \
    do                                                                             \
    {                                                                              \
        if (_MI_PRINT_GetDebugLevel(MI_PRINT_MODULE_NAME) >= MI_DBG_ERR)           \
        {                                                                          \
            printf(ASCII_COLOR_RED "[MI ERR ]: %s[%d]: ", __FUNCTION__, line);     \
            printf(fmt, ##args);                                                   \
            printf(ASCII_COLOR_END);                                               \
        }                                                                          \
    } while (0)

#define DBG_WRN(line, fmt, args...)                                                \
    do                                                                             \
    {                                                                              \
        if (_MI_PRINT_GetDebugLevel(MI_PRINT_MODULE_NAME) >= MI_DBG_WRN)           \
        {                                                                          \
            printf(ASCII_COLOR_YELLOW "[MI WRN ]: %s[%d]: ", __FUNCTION__, line);  \
            printf(fmt, ##args);                                                   \
            printf(ASCII_COLOR_END);                                               \
        }                                                                          \
    } while (0)

#define DBG_INFO(line, fmt, args...)                                               \
    do                                                                             \
    {                                                                              \
        if (_MI_PRINT_GetDebugLevel(MI_PRINT_MODULE_NAME) >= MI_DBG_INFO)          \
        {                                                                          \
            printf(ASCII_COLOR_GREEN "[MI INFO]:%s[%d]: ", __FUNCTION__, line);    \
            printf(fmt, ##args);                                                   \
            printf(ASCII_COLOR_END);                                               \
        }                                                                          \
    } while (0)

#endif
