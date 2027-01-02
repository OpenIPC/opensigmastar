#ifndef _MI_VENC_LOG_H_
#define _MI_VENC_LOG_H_

#include <linux/kern_levels.h>
#include "mi_common_datatype.h"
#include "internal/kernel/mi_print.h"

MI_BOOL IS_PRINT_MATCH_venc(int level, const char *file, const char *func);

#define MI_PRINT_MATCH IS_PRINT_MATCH_venc

#define MI_VENC_KMSG(line, fmt, args...) MI_PRINT(4, 4, KERN_DEBUG, "", line, fmt, ##args)
#define MI_VENC_INFO(line, fmt, args...) MI_PRINT(5, 5, KERN_DEBUG, "", line, fmt, ##args)

#endif
