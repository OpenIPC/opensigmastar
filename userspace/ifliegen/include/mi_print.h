#ifndef _MI_PRINT_H_
#define _MI_PRINT_H_

#include <stdio.h>

#include "mi_common_datatype.h"
#include "mi_device_attr.h"

extern mi_device_attr_t stDeviceAttr __asm__("stDeviceAttr" MI_MODULE_NAME);

MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(mi_device_attr_t *pstDeviceAttr);

#define _MI_PRINT(level, color, tag, fmt, args...)                     \
    do                                                                 \
    {                                                                  \
        if (_MI_PRINT_GetDebugLevel(&stDeviceAttr) >= (level))         \
        {                                                              \
            printf(color "[MI " tag "%s[%d]: ", __FUNCTION__, __LINE__); \
            printf(fmt, ##args);                                       \
            printf(ASCII_COLOR_END);                                   \
        }                                                              \
    } while (0)

#define DBG_ERR(fmt, args...)  _MI_PRINT(MI_DBG_ERR, ASCII_COLOR_RED, "ERR ]: ", fmt, ##args)
#define DBG_WRN(fmt, args...)  _MI_PRINT(MI_DBG_WRN, ASCII_COLOR_YELLOW, "WRN ]: ", fmt, ##args)
#define DBG_INFO(fmt, args...) _MI_PRINT(MI_DBG_INFO, ASCII_COLOR_GREEN, "INFO]:", fmt, ##args)

#endif
