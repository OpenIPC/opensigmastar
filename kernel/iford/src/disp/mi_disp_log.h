#ifndef _MI_DISP_LOG_H_
#define _MI_DISP_LOG_H_

#include <linux/kern_levels.h>
#include "mi_common_datatype.h"
#include "internal/kernel/mi_print.h"

MI_BOOL IS_PRINT_MATCH_disp(int level, const char *file, const char *func);

#define MI_PRINT_MATCH IS_PRINT_MATCH_disp

#define DISP_DBG_PRINT(fmt, args...) MI_SYS_Proc_Print(1, 0, KERN_DEBUG, "\x1b[1;37m", fmt, IS_PRINT_MATCH_disp, "", "", "", ##args)

#endif
