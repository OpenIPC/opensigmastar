#ifndef _IMPL_SYS_HAL_COMMON_HAL_CMDQ_DBG_H_
#define _IMPL_SYS_HAL_COMMON_HAL_CMDQ_DBG_H_

#include "../mi_sys_local.h"

#define CMDQ_DBG_LVL_CMD 0x1
#define CMDQ_DBG_LVL_BUF 0x2
#define CMDQ_DBG_LVL_IRQ 0x4

#define CMDQ_DBG(line, lvl, fmt, args...)  \
    do                                     \
    {                                      \
        if (CMDQ_Log_Get() & (lvl))        \
        {                                  \
            DBG_DEBUG(line, fmt, ##args);  \
        }                                  \
    } while (0)

int CMDQ_Log_Get(void);

#endif
