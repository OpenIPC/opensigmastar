#ifndef _ISP_CMD_H_
#define _ISP_CMD_H_

#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"

/*
 * Commands of a driver that runs on an RTOS beside Linux, with exposure, white
 * balance and focus on its side.
 */
#define MI_ISP_CUS3A_INIT        _IOW('i', 37, MI_ISP_DEV)
#define MI_ISP_CUS3A_RELEASE     _IOW('i', 38, MI_ISP_DEV)
#define MI_ISP_CUS3A_ENABLE_AE   _IOW('i', 39, MI_ISP_IoctlCus3AChEn_t)
#define MI_ISP_CUS3A_ENABLE_AWB  _IOW('i', 40, MI_ISP_IoctlCus3AChEn_t)
#define MI_ISP_CUS3A_ENABLE_AF   _IOW('i', 41, MI_ISP_IoctlCus3AChEn_t)
#define MI_ISP_CUS3A_COND_ENABLE _IOWR('i', 42, MI_ISP_IoctlCus3ACondWait_t)
#define MI_ISP_CUS3A_COND_WAIT   _IOWR('i', 43, MI_ISP_IoctlCus3ACondWait_t)
#define MI_ISP_CUS3A_COND_ARM    _IOWR('i', 44, MI_ISP_IoctlCus3ACondWait_t)

typedef struct MI_ISP_IoctlCus3AChEn_s
{
    MI_ISP_DEV     DevId;
    MI_ISP_CHANNEL ChnId;
    MI_BOOL        bEn;
} MI_ISP_IoctlCus3AChEn_t;

typedef struct MI_ISP_IoctlCus3ACondWait_s
{
    MI_ISP_DEV     DevId;
    MI_ISP_CHANNEL ChnId;
    MI_U32         u32AlgoType;
    MI_U8          bEnable;
    MI_U32         u32TimeWait;
} MI_ISP_IoctlCus3ACondWait_t;

typedef struct MI_ISP_IoctlAllMhalChnId_s
{
    MI_ISP_DEV     DevId;
    MI_ISP_CHANNEL ChnId;
    MI_U32         u32MhalChnNum;
    MI_U32         au32MhalChnId[8];
} MI_ISP_IoctlAllMhalChnId_t;

#endif
