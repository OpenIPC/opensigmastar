#ifndef _MI_IPU_LOG_H_
#define _MI_IPU_LOG_H_

#include "mi_common_datatype.h"
#include "internal/kernel/mi_print.h"

MI_BOOL IS_PRINT_MATCH_ipu(int level, const char *file, const char *func);

#define MI_PRINT_MATCH IS_PRINT_MATCH_ipu

#endif
