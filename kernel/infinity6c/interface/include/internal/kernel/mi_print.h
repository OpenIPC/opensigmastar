#ifndef _INTERFACE_INCLUDE_INTERNAL_KERNEL_MI_PRINT_H_
#define _INTERFACE_INCLUDE_INTERNAL_KERNEL_MI_PRINT_H_

#include "mi_common_datatype.h"

MI_S32 MI_SYS_Proc_Print(int level, int logv, const char *kmsgfmt, const char *color, const char *fmt, void *fP_printMatch, const char *file, ...);

MI_BOOL IS_PRINT_MATCH_ldc(int level, const char *file, const char *func);

MI_BOOL IS_PRINT_MATCH_venc(int level, const char *file, const char *func);

#endif
