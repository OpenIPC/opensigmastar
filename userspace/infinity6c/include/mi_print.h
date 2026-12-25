#ifndef _MI_PRINT_H_
#define _MI_PRINT_H_

#include <stdio.h>

#include "mi_common_datatype.h"

MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(const char *name);

#define DBG_ERR(fmt, args...)                                                           \
    do                                                                                  \
    {                                                                                   \
        if (_MI_PRINT_GetDebugLevel(MI_MODULE_NAME) >= MI_DBG_ERR)                      \
        {                                                                               \
            printf(ASCII_COLOR_RED "[MI ERR ]: %s[%d]: ", __FUNCTION__, __LINE__);      \
            printf(fmt, ##args);                                                        \
            printf(ASCII_COLOR_END);                                                    \
        }                                                                               \
    } while (0)

#define DBG_WRN(fmt, args...)                                                           \
    do                                                                                  \
    {                                                                                   \
        if (_MI_PRINT_GetDebugLevel(MI_MODULE_NAME) >= MI_DBG_WRN)                      \
        {                                                                               \
            printf(ASCII_COLOR_YELLOW "[MI WRN ]: %s[%d]: ", __FUNCTION__, __LINE__);   \
            printf(fmt, ##args);                                                        \
            printf(ASCII_COLOR_END);                                                    \
        }                                                                               \
    } while (0)

#define DBG_INFO(fmt, args...)                                                          \
    do                                                                                  \
    {                                                                                   \
        if (_MI_PRINT_GetDebugLevel(MI_MODULE_NAME) >= MI_DBG_INFO)                     \
        {                                                                               \
            printf(ASCII_COLOR_GREEN "[MI INFO]:%s[%d]: ", __FUNCTION__, __LINE__);     \
            printf(fmt, ##args);                                                        \
            printf(ASCII_COLOR_END);                                                    \
        }                                                                               \
    } while (0)

#endif
