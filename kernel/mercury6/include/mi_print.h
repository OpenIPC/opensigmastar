#ifndef _MI_PRINT_H_
#define _MI_PRINT_H_

#include "mi_common_datatype.h"

void MI_SYS_LOG_IMPL_PrintLog(const char *format, ...);

MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void);

MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *str);

MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *str);

MI_S32 MI_COMMON_Print(const char *fmt, ...);

#endif
