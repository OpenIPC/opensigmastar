#ifndef _INTERFACE_INCLUDE_INTERNAL_KERNEL_MI_PRINT_H_
#define _INTERFACE_INCLUDE_INTERNAL_KERNEL_MI_PRINT_H_

#include "mi_common_datatype.h"

void *MI_SYS_Proc_FuncName(void);

MI_S32 MI_SYS_Proc_Print(int level, int logv, const char *kmsgfmt, const char *color, const char *fmt, void *fP_printMatch, const char *file, ...);

MI_BOOL IS_PRINT_MATCH_vif(int level, const char *file, const char *func);

void MI_SYS_Proc_BugOn(MI_U32 u32Line);

#define MI_PRINT(level, logv, prefix, color, line, fmt, args...) \
    MI_SYS_Proc_Print(level, logv, prefix, color, fmt, MI_PRINT_MATCH, __FILE__, MI_SYS_Proc_FuncName(), line, ##args)

#define DBG_ERR(line, fmt, args...)      MI_PRINT(1, 1, "", "\x1b[1;31m", line, fmt, ##args)
#define DBG_WRN(line, fmt, args...)      MI_PRINT(2, 2, "", "\x1b[1;33m", line, fmt, ##args)
#define DBG_API(line, fmt, args...)      MI_PRINT(3, 3, "", "\x1b[1;36m", line, fmt, ##args)
#define DBG_ENTER(line, fmt, args...)    MI_PRINT(3, 8, "", "\x1b[1;36m", line, fmt, ##args)
#define DBG_EXIT_OK(line, fmt, args...)  MI_PRINT(3, 9, "", "\x1b[1;36m", line, fmt, ##args)
#define DBG_EXIT_ERR(line, fmt, args...) MI_PRINT(1, 10, "", "\x1b[1;31m", line, fmt, ##args)
#define DBG_KMSG(line, fmt, args...)     MI_PRINT(4, 4, "", "\x1b[0;37m", line, fmt, ##args)
#define DBG_INFO(line, fmt, args...)     MI_PRINT(5, 5, "", "\x1b[1;32m", line, fmt, ##args)
#define DBG_DEBUG(line, fmt, args...)    MI_PRINT(6, 6, "", "\x1b[1;32m", line, fmt, ##args)
#define DBG_TRACE(line, fmt, args...)    MI_PRINT(7, 7, "", "\x1b[1;32m", line, fmt, ##args)

#define MI_BUG_ON(line, exp)         \
    do                               \
    {                                \
        if (exp)                     \
        {                            \
            MI_SYS_Proc_BugOn(line); \
        }                            \
    } while (0)

#endif
