#ifndef _VIF_MACROS_H_
#define _VIF_MACROS_H_

#include "mi_module_define.h"

#define VIF_LOG_MSG 0x1
#define VIF_LOG_ERR 0x2

#define VIF_DRV_MSG(fmt, args...)            \
    do                                       \
    {                                        \
        if (DRV_VIF_GetLogLv() & VIF_LOG_MSG) \
            CamOsPrintf(fmt, ##args);        \
    } while (0)
#define VIF_DRV_ERR(fmt, args...)            \
    do                                       \
    {                                        \
        if (DRV_VIF_GetLogLv() & VIF_LOG_ERR) \
            CamOsPrintf(fmt, ##args);        \
        DRV_VIF_SetLastErrMsg(fmt, ##args);  \
    } while (0)

#define DRV_VIF_FRAME_INFO_MAX 4
#define MI_VIF_DBG_BUFFER  0x1
#define MI_VIF_DBG_DEV     0x2
#define MI_VIF_DBG_FLOW    0x8
#define MI_VIF_DBG_ISR     0x4
#define MI_VIF_DBG_STR     0x10
#define MI_VIF_DBG_LATENCY 0x80
#define MI_VIF_DBG_AOV     0x100
#define MI_VIF_NOW_US(us)                 \
    do                                    \
    {                                     \
        CamOsTimespec_t stTime1;          \
        CamOsGetMonotonicTime(&stTime1);  \
        (us) = MI_VIF_TIME_US(stTime1);   \
    } while (0)
#define MI_VIF_DEV_DBG(dev, mask, line, fmt, args...)                                                                 \
    do                                                                                                                \
    {                                                                                                                 \
        MI_U32 devLevel = MI_VIF_DEBUG_GetDevDebugLevel(dev);                                                         \
        MI_U64 u64Time;                                                                                               \
        {                                                                                                             \
            CamOsTimespec_t stTime1;                                                                                  \
            CamOsGetMonotonicTime(&stTime1);                                                                          \
            u64Time = MI_VIF_TIME_US(stTime1);                                                                        \
        }                                                                                                             \
        if (devLevel & (mask))                                                                                        \
        {                                                                                                             \
            MI_SYS_PROC_Print(4, 0, "\001" "c" "\001" "7", "\x1b[1;37m", "[%llu][%s]:[%d]" fmt,                       \
                              MI_PRINT_MATCH_NAME(EXTRA_MODULE_NAME), "", "", "", u64Time, __FUNCTION__, line, ##args); \
        }                                                                                                             \
    } while (0)
#define MI_VIF_PRINT(fmt, args...) \
    MI_SYS_PROC_Print(4, 0, "\001" "c" "\001" "7", "\x1b[1;37m", fmt, MI_PRINT_MATCH_NAME(EXTRA_MODULE_NAME), "", "", "", ##args)
#define MI_VIF_PRINT_DEBUG(fmt, args...) \
    MI_SYS_PROC_Print(1, 0, "\001" "7", "\x1b[0;37m", fmt, MI_PRINT_MATCH_NAME(EXTRA_MODULE_NAME), "", "", "", ##args)
#define MI_VIF_CHECK_POINTER(line, ptr)        \
    do                                         \
    {                                          \
        if ((ptr) == NULL)                     \
        {                                      \
            DBG_ERR(line, "NULL pointer!!!\n"); \
            return MI_ERR_VIF_INVALID_NULL_PTR; \
        }                                      \
    } while (0)
#define DRV_VIF_INPUT_CHN(input_id) ((input_id)*4)
#define MI_VIF_DEV_NUM_MAX       (MI_VIF_GROUP_NUM_MAX * MI_VIF_DEV_NUM_PER_GROUP)
#define MI_VIF_DEV_NUM_PER_GROUP 4
#define MI_VIF_PORT_NUM_MAX      1
#define MI_VIF_DRV_OUTPUT_NUM    8
#define MI_VIF_GROUP_OF(dev)     ((dev) / MI_VIF_DEV_NUM_PER_GROUP)
#define MI_VIF_DEV_OF(dev)       ((dev) % MI_VIF_DEV_NUM_PER_GROUP)
#define MI_VIF_DEV_RES(dev)      (&gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(dev)].stDevRes[MI_VIF_DEV_OF(dev)])
#define MI_VIF_EXTERNAL_CONFIG_LEN 128
#define MI_VIF_GROUP_NUM_MAX     3
#define MI_VIF_OUTPUT_NUM_MAX    5
#define MI_VIF_TIME_US(ts) ((MI_U64)(ts).nNanoSec / 1000 + (MI_U64)(ts).nSec * 1000000)
#define VIF_PHY_CHN_MAX    8
#define VIF_PHY_INPUT_MAX  2
#define VIF_PHY_OUTPUT_MAX 6
#define VIF_VIRT_CHN_MAX 12
#define VIF_VIRT_INPUT_MAX 3

#endif
