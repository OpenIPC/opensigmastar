#ifndef _MI_PRINT_H_
#define _MI_PRINT_H_


#include "mi_common_datatype.h"

void *MI_SYS_PROC_FuncName(void);

MI_S32 MI_SYS_PROC_Print(unsigned int level, unsigned int logv, const char *kmsgfmt, const char *color, const char *fmt, void *fP_printMatch, const char *file, ...);

MI_BOOL IS_PRINT_MATCH_vif(unsigned int level, const char *file, const char *func);

#endif
