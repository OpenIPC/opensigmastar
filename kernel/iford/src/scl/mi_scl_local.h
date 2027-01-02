#ifndef _IMPL_SCL_MI_SCL_LOCAL_H_
#define _IMPL_SCL_MI_SCL_LOCAL_H_

#include "mi_common_datatype.h"
#include "internal/kernel/mi_print.h"
#include <linux/kern_levels.h>

MI_BOOL IS_PRINT_MATCH_scl(int level, const char *file, const char *func);

#undef MI_PRINT_MATCH
#define MI_PRINT_MATCH IS_PRINT_MATCH_scl

#define SCL_DBG_PRINT(fmt, args...) MI_SYS_Proc_Print(4, 0, KERN_CONT KERN_DEBUG, NULL, fmt, IS_PRINT_MATCH_scl, "", "", "", ##args)
#define SCL_KMSG(line, fmt, args...) MI_PRINT(4, 4, KERN_DEBUG, "\x1b[1;37m", line, fmt, ##args)

#endif
