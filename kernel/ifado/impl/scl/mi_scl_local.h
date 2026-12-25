#ifndef _IMPL_SCL_MI_SCL_LOCAL_H_
#define _IMPL_SCL_MI_SCL_LOCAL_H_

#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"

MI_BOOL IS_PRINT_MATCH_scl(int level, const char *file, const char *func);

#undef MI_PRINT_MATCH
#define MI_PRINT_MATCH IS_PRINT_MATCH_scl

#endif
