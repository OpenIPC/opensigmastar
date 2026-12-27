#ifndef _ISP_POLL_H_
#define _ISP_POLL_H_

#include "cam_os_wrapper.h"

typedef enum
{
    E_ISP_POLL_EVENT_FRAME = 0,
    E_ISP_POLL_EVENT_REOPEN = 1,
    E_ISP_POLL_EVENT_RESUME = 2,
    E_ISP_POLL_EVENT_ALGO = 3,
    E_ISP_POLL_EVENT_DBG = 4,
    E_ISP_POLL_EVENT_MAX = 5,
} ISP_PollEventType_e;

int DRV_ISP_PollInit(u32 dev);
int DRV_ISP_PollDeinit(u32 dev);
int DRV_ISP_PollTriggerEvent(u32 dev, u32 chn, u32 eventType, u32 data, u8 enable);

#endif
