#ifndef _MI_ISP_LOG_H_
#define _MI_ISP_LOG_H_

#include <linux/kern_levels.h>
#include "mi_common_datatype.h"
#include "internal/kernel/mi_print.h"

MI_BOOL IS_PRINT_MATCH_isp(int level, const char *file, const char *func);

#define MI_PRINT_MATCH IS_PRINT_MATCH_isp

#define ISP_DBG_PRINT(fmt, args...) MI_SYS_Proc_Print(4, 0, KERN_CONT KERN_DEBUG, NULL, fmt, IS_PRINT_MATCH_isp, "", "", "", ##args)

#endif
