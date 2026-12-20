#ifndef _MI_PRINT_H_
#define _MI_PRINT_H_

#include <stdio.h>
#include "mi_common_datatype.h"

#define ASCII_COLOR_RED    "\033[1;31m"
#define ASCII_COLOR_YELLOW "\033[1;33m"
#define ASCII_COLOR_GREEN  "\033[1;32m"
#define ASCII_COLOR_END    "\033[0m"

MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(const char *name);

#define MI_PRINT_DBG(level, line, prefix, fmt, args...)            \
    do                                                             \
    {                                                              \
        if (_MI_PRINT_GetDebugLevel(MI_MODULE_NAME) >= (level))    \
        {                                                          \
            printf(prefix, __FUNCTION__, line);                    \
            printf(fmt, ##args);                                   \
            printf(ASCII_COLOR_END);                               \
        }                                                          \
    } while (0)

#define DBG_ERR(line, fmt, args...)  MI_PRINT_DBG(MI_DBG_ERR, line, ASCII_COLOR_RED "[MI ERR ]: %s[%d]: ", fmt, ##args)
#define DBG_WRN(line, fmt, args...)  MI_PRINT_DBG(MI_DBG_WRN, line, ASCII_COLOR_YELLOW "[MI WRN ]: %s[%d]: ", fmt, ##args)
#define DBG_INFO(line, fmt, args...) MI_PRINT_DBG(MI_DBG_INFO, line, ASCII_COLOR_GREEN "[MI INFO]:%s[%d]: ", fmt, ##args)

#endif
