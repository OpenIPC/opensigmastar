#ifndef _MI_PRINT_H_
#define _MI_PRINT_H_

#include "mi_common_datatype.h"

void MI_SYS_LOG_IMPL_PrintLog(const char *format, ...);

MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void);

MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *str);

MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *str);

MI_S32 MI_COMMON_Print(const char *fmt, ...);

/*
 * _line is the number the message carries, a fixed one, so that a log reads
 * the same whatever happens to the file.
 */
#define MI_DBG_PRINT(_level, _line, _fmt, ...)                                          \
    do {                                                                                \
        if (MI_DEVICE_GetDebugLevel() >= _level || MI_DEVICE_IsDebugFuncMatch(__func__) \
            || MI_DEVICE_IsDebugFileMatch(__FILE__))                                    \
            MI_SYS_LOG_IMPL_PrintLog(_fmt "\x1b[0m", __func__, _line, ##__VA_ARGS__);   \
    } while (0)

#define DBG_ERR(_line, _fmt, ...)       MI_DBG_PRINT(MI_DBG_ERR, _line, "\x1b[1;31m[MI ERR ]: %s[%d]: " _fmt, ##__VA_ARGS__)
#define DBG_WRN(_line, _fmt, ...)       MI_DBG_PRINT(MI_DBG_WRN, _line, "\x1b[1;33m[MI WRN ]: %s[%d]: " _fmt, ##__VA_ARGS__)
#define DBG_INFO(_line, _fmt, ...)      MI_DBG_PRINT(MI_DBG_INFO, _line, "\x1b[1;32m[MI INFO]:%s[%d]: " _fmt, ##__VA_ARGS__)
#define DBG_ENTER(_line, _fmt, ...)     MI_DBG_PRINT(MI_DBG_KMSG, _line, "\x1b[1;36m>>>%s[%d] \n" _fmt, ##__VA_ARGS__)
#define DBG_EXIT_OK(_line, _fmt, ...)   MI_DBG_PRINT(MI_DBG_KMSG, _line, "\x1b[1;36m<<<%s[%d] \n" _fmt, ##__VA_ARGS__)
#define DBG_EXIT_ERR(_line, _fmt, ...)  MI_DBG_PRINT(MI_DBG_ERR, _line, "\x1b[1;31m<<<%s[%d] " _fmt, ##__VA_ARGS__)

#endif
