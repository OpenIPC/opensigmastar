#ifndef _MI_RGN_DEBUG_H_
#define _MI_RGN_DEBUG_H_

#include "mi_sys_debug.h"

#define DBG_ENTER(line) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m>>>%s[%d] ", "\n")
#define DBG_EXIT_OK(line) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m<<<%s[%d] ", "\n")
#define DBG_EXIT_ERR(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_ERR, line, "\033[1;31m<<<%s[%d] ", fmt, ##args)

#define MI_RGN_PTR_CHECK(line, pointer, err)                                                       \
    do                                                                                             \
    {                                                                                              \
        if ((pointer) == NULL)                                                                     \
        {                                                                                          \
            DBG_EXIT_ERR(line, "parameter pointer is null.[%s,%d]\n", __FUNCTION__, line);         \
            err;                                                                                   \
        }                                                                                          \
    } while (0)

#define MI_RGN_RANGE_CHECK(line, para, min, max, err)                                                          \
    do                                                                                                         \
    {                                                                                                          \
        if ((para) < (min) || (para) > (max))                                                                  \
        {                                                                                                      \
            DBG_EXIT_ERR(line, " parameter is out of range.[%s,%d][MIN %d MAX %d PARA %d]\n", __FUNCTION__, line, \
                         min, max, para);                                                                      \
            err;                                                                                               \
        }                                                                                                      \
    } while (0)

#endif
