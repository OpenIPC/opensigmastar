#ifndef _INTERFACE_INCLUDE_DEBUG_MI_VIF_DEBUG_H_
#define _INTERFACE_INCLUDE_DEBUG_MI_VIF_DEBUG_H_

typedef enum
{
    E_MI_VIF_MODE_ONCE = 0,
    E_MI_VIF_MODE_ONCE_VFC_PPS = 1,
    E_MI_VIF_MODE_CONSTANT = 2,
    E_MI_VIF_MODE_CONSTANT_VFC = 3,
} MI_VIF_DEBUG_ChangeBufMode_e;

#define MI_VIF_DBG_BUFFER  0x1
#define MI_VIF_DBG_DEV     0x2
#define MI_VIF_DBG_ISR     0x4
#define MI_VIF_DBG_FLOW    0x8
#define MI_VIF_DBG_LATENCY 0x80

#define MI_VIF_TIME_US(ts) ((MI_U64)(ts).nNanoSec / 1000 + (MI_U64)(ts).nSec * 1000000)

#define MI_VIF_DEV_DBG(dev, mask, line, fmt, args...)                                                                 \
    do                                                                                                                \
    {                                                                                                                 \
        MI_U64 u64DbgTime;                                                                                            \
        MI_U8 u8DbgLevel = MI_VIF_DEBUG_GetDevDebugLevel(dev);                                                        \
        {                                                                                                             \
            CamOsTimespec_t stDbgTs;                                                                                  \
            CamOsGetMonotonicTime(&stDbgTs);                                                                          \
            u64DbgTime = MI_VIF_TIME_US(stDbgTs);                                                                     \
        }                                                                                                             \
        if (u8DbgLevel & (mask))                                                                                      \
        {                                                                                                             \
            MI_SYS_Proc_Print(4, 0, "\001" "c" "\001" "7", "\x1b[1;37m", "[%llu][%s]:[%d]" fmt, IS_PRINT_MATCH_vif, "",\
                              "", "", u64DbgTime, __FUNCTION__, line, ##args);                                        \
        }                                                                                                             \
    } while (0)

#endif
