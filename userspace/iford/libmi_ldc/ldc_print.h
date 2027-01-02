#ifndef _LDC_PRINT_H_
#define _LDC_PRINT_H_

#define MI_MODULE_NAME "ldc"

#include "mi_print.h"

#define DBG_ENTER(fmt, args...)                                                               \
    do                                                                            \
    {                                                                             \
        if (_MI_PRINT_GetDebugLevel(MI_MODULE_NAME) >= MI_DBG_API)                \
        {                                                                         \
            printf(ASCII_COLOR_BLUE ">>>%s[%d] \n", __FUNCTION__, __LINE__);      \
            printf(fmt "\n", ##args);                                            \
            printf(ASCII_COLOR_END);                                              \
        }                                                                         \
    } while (0)

#define DBG_EXIT(fmt, args...)                                                                \
    do                                                                            \
    {                                                                             \
        if (_MI_PRINT_GetDebugLevel(MI_MODULE_NAME) >= MI_DBG_API)                \
        {                                                                         \
            printf(ASCII_COLOR_BLUE "<<<%s[%d] \n", __FUNCTION__, __LINE__);      \
            printf(fmt "\n", ##args);                                            \
            printf(ASCII_COLOR_END);                                              \
        }                                                                         \
    } while (0)

#define LDC_ASSERT(cond)                                                                      \
    do                                                                                        \
    {                                                                                         \
        if (!(cond))                                                                          \
        {                                                                                     \
            printf("ASSERT FAIL: %s %s %d\n", __FILE__, __PRETTY_FUNCTION__, __LINE__);       \
            *(volatile int *)NULL = 0;                                                        \
        }                                                                                     \
    } while (0)

#endif
