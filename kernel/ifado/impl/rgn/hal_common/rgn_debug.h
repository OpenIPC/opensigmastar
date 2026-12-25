#ifndef _IMPL_RGN_HAL_COMMON_RGN_DEBUG_H_
#define _IMPL_RGN_HAL_COMMON_RGN_DEBUG_H_

#include "../../common/hal_common/mhal_common.h"
#include "cam_os_wrapper.h"

extern MS_U32 g_u32DebugLevel;

#define RGN_ERR(line, fmt, args...) CamOsPrintf("\x1b[1;31mRGN_ERR[%s, %d] > " fmt "\x1b[m\n", __FUNCTION__, line, ##args)

#define RGN_INFO(line, fmt, args...)                                                               \
    do                                                                                             \
    {                                                                                              \
        if (g_u32DebugLevel & RGN_DBG_IF)                                                          \
        {                                                                                          \
            CamOsPrintf("\x1b[1;32mRGN_INFO[%s, %d] > " fmt "\x1b[m\n", __FUNCTION__, line, ##args); \
        }                                                                                          \
    } while (0)

#define RGN_DBG(mask, line, fmt, args...)                                                  \
    do                                                                                     \
    {                                                                                      \
        if (g_u32DebugLevel & (mask))                                                      \
        {                                                                                  \
            CamOsPrintf("[RGN_DBG] [%s, %d] > " fmt "\n", __FUNCTION__, line, ##args);     \
        }                                                                                  \
    } while (0)

#define RGN_DBG_INFO 0x1
#define RGN_DBG_IF 0x2
#define RGN_DBG_GOP 0x4
#define RGN_DBG_MFF 0x8
#define RGN_DBG_CMDQ 0x80

#endif
