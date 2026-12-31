#ifndef _MI_SYS_DEBUG_H_
#define _MI_SYS_DEBUG_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_print.h"

/* the levels the driver was built with: API and KMSG are the other way round in the public header */
#define MI_SYS_DBG_LEVEL_API  3
#define MI_SYS_DBG_LEVEL_KMSG 4

#define MI_SYS_BUG_ON(line, exp)                                                         \
    do                                                                                   \
    {                                                                                    \
        if (exp)                                                                         \
        {                                                                                \
            MI_COMMON_Print("[%s][%d]Case %s BUG ON!!!\n", __PRETTY_FUNCTION__, line, #exp); \
            BUG();                                                                       \
        }                                                                                \
    } while (0)

#define MI_SYS_DBG_PRINT(level, line, prefix, fmt, args...)                                         \
    do                                                                                              \
    {                                                                                               \
        if (MI_DEVICE_GetDebugLevel() >= (level) || MI_DEVICE_IsDebugFuncMatch(__FUNCTION__)        \
            || MI_DEVICE_IsDebugFileMatch(__FILE__))                                                \
            MI_SYS_LOG_IMPL_PrintLog(prefix fmt "\033[0m", __FUNCTION__, line, ##args);             \
    } while (0)

#define MI_SYS_POISON(line, ptr)                                                      \
    do                                                                                \
    {                                                                                 \
        int cur_size = sizeof(*(ptr));                                                \
        long unsigned int *local_ptr = (long unsigned int *)(ptr);                    \
        while (cur_size > 0)                                                          \
        {                                                                             \
            *local_ptr++ = line;                                                      \
            cur_size -= sizeof(long unsigned int);                                    \
        }                                                                             \
    } while (0)

#define MI_SYS_ASSERT(line, x)                                                        \
    do                                                                                \
    {                                                                                 \
        if (!(x))                                                                     \
        {                                                                             \
            CamOsPrintf("%s %d \n", __FUNCTION__, line);                              \
            BUG_ON(!(x));                                                             \
        }                                                                             \
    } while (0)

#define MI_SYS_SET_MAGIC(line, p, m)                                                  \
    do                                                                                \
    {                                                                                 \
        MI_SYS_ASSERT(line, p);                                                       \
        (p)->magic = (m);                                                             \
    } while (0)

#define MI_SYS_CHECK_MAGIC(line, p, type, m)                                          \
    do                                                                                \
    {                                                                                 \
        MI_SYS_ASSERT(line, p);                                                       \
        if ((p)->magic != (m))                                                        \
        {                                                                             \
            CamOsPrintf("Magic '%s' = '0x%08x'\n", #type, m);                         \
            CamOsPrintf("     current magic is '0x%08x\n", (p)->magic);               \
            MI_SYS_BUG_ON(line, 1);                                                   \
        }                                                                             \
    } while (0)

#define MI_SYS_CLEAR_MAGIC(line, p)                                                   \
    do                                                                                \
    {                                                                                 \
        MI_SYS_ASSERT(line, p);                                                       \
        MI_SYS_ASSERT(line, (p)->magic);                                              \
        (p)->magic = 0;                                                               \
    } while (0)

#define MI_SYS_PRINTK_OR_KMSG(cond, line, fmt, args...)                                          \
    do                                                                                          \
    {                                                                                           \
        if (cond)                                                                               \
            CamOsPrintf(KERN_WARNING "[%s]:[%d]" fmt, __FUNCTION__, line, ##args);              \
        else                                                                                    \
            MI_SYS_DBG_PRINT(MI_SYS_DBG_LEVEL_KMSG, line, "\033[1;32m[MI INFO]: %s[%d]: ", fmt, ##args);  \
    } while (0)

#define DBG_ERR(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_ERR, line, "\033[1;31m[MI ERR ]: %s[%d]: ", fmt, ##args)
#define DBG_WRN(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_WRN, line, "\033[1;33m[MI WRN ]: %s[%d]: ", fmt, ##args)
#define DBG_KMSG(line, fmt, args...) MI_SYS_DBG_PRINT(MI_SYS_DBG_LEVEL_KMSG, line, "\033[1;32m[MI INFO]: %s[%d]: ", fmt, ##args)
#define DBG_INFO(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_INFO, line, "\033[1;32m[MI INFO]:%s[%d]: ", fmt, ##args)

#define DBG_ENTER(line) MI_SYS_DBG_PRINT(MI_SYS_DBG_LEVEL_API, line, "\033[1;36m>>>%s[%d] ", "\n")
#define DBG_ENTER_ARG(line, fmt, args...) MI_SYS_DBG_PRINT(MI_SYS_DBG_LEVEL_API, line, "\033[1;36m>>>%s[%d] \n", fmt, ##args)
#define DBG_EXIT_OK(line) MI_SYS_DBG_PRINT(MI_SYS_DBG_LEVEL_API, line, "\033[1;36m<<<%s[%d] ", "\n")
#define DBG_EXIT_ARG(line, fmt, args...) MI_SYS_DBG_PRINT(MI_SYS_DBG_LEVEL_API, line, "\033[1;36m<<<%s[%d] \n", fmt, ##args)
#define DBG_EXIT_ERR(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_ERR, line, "\033[1;31m<<<%s[%d] ", fmt, ##args)

#define MI_SYS_BUG(line) MI_SYS_BUG_ON(line, 1)

#define MI_SYS_BUG_TEXT(line, text)                                                      \
    do                                                                                   \
    {                                                                                    \
        MI_COMMON_Print("[%s][%d]Case %s BUG ON!!!\n", __PRETTY_FUNCTION__, line, text); \
        BUG();                                                                           \
    } while (0)

#define MI_SYS_POISON_MEM(line, ptr)                                       \
    do                                                                     \
    {                                                                      \
        int cur_size = 0;                                                  \
        unsigned long *local_ptr = (unsigned long *)(ptr);                 \
        while (cur_size < sizeof(*(ptr)))                                  \
        {                                                                  \
            *local_ptr++ = line;                                           \
            cur_size += sizeof(unsigned long);                             \
        }                                                                  \
    } while (0)

#define MI_SYS_FILL_LINE(line, ptr)                                        \
    do                                                                     \
    {                                                                      \
        MI_U32 *fill_ptr = (MI_U32 *)(ptr);                                \
        while (fill_ptr != (MI_U32 *)((char *)(ptr) + sizeof(*(ptr))))     \
            *fill_ptr++ = line;                                            \
    } while (0)

#define MI_SYS_FILL_LINE_NUM(p, size) \
    do { MI_U32 *__pu32 = (MI_U32 *)(p); while (__pu32 != (MI_U32 *)((char *)(p) + (size))) *__pu32++ = __LINE__; } while (0)

#endif
