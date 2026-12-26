#ifndef _MI_SYS_TIMER_H_
#define _MI_SYS_TIMER_H_

typedef struct MI_SYS_TIMER_Info_s MI_SYS_TIMER_Info_t;
typedef struct MI_SYS_TIMER_RegisterInfo_s MI_SYS_TIMER_RegisterInfo_t;

#include "drv_timer.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal_rel.h"

struct MI_SYS_TIMER_RegisterInfo_s
{
    MI_SYS_DRV_HANDLE miSysDrvHandle;
    MI_S32 (*pHwTimer)(void *);
    MI_BOOL bUsed;
    MI_BOOL bEnable;
    MI_U32 u32CostTimer;
    MI_U32 u32TimeMs;
    MI_S32 s32TimerCnt;
    MI_S32 s32ConsumableCnt;
    void *pUsrData;
};

typedef struct MI_SYS_TIMER_RegisterInfo_s MI_SYS_TIMER_RegisterInfo_t;

struct MI_SYS_TIMER_Info_s
{
    drv_timer_handle handle;
    MI_BOOL bEnable;
    MI_U32 u32TriggerInterval;
    MI_SYS_TIMER_RegisterInfo_t stHwTimerRegisterInfo[16];
};

typedef struct MI_SYS_TIMER_Info_s MI_SYS_TIMER_Info_t;

MI_S32 MI_SYS_TIMER_Register(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 (*hw_timer)(void *), void *pUsrData, MI_U32 u32TimeMs, void **pHwTimerHandle);

MI_S32 MI_SYS_TIMER_Enable(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle);

MI_S32 MI_SYS_TIMER_Disable(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle);

MI_S32 MI_SYS_TIMER_Mod(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle, MI_U32 u32TimeMs, MI_S32 s32TimerCnt);

MI_S32 MI_SYS_TIMER_UnRegister(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle);

void MI_SYS_TIMER_Deinit(void);

#endif
