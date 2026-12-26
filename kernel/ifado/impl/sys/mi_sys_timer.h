#ifndef _IMPL_SYS_MI_SYS_TIMER_H_
#define _IMPL_SYS_MI_SYS_TIMER_H_

#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "drv_timer.h"
#include "mi_common_datatype.h"

struct MI_SYS_Timer_RegisterInfo_s
{
    MI_SYS_DRV_HANDLE miSysDrvHandle;
    MI_S32 (*hw_timer)(void *);
    MI_BOOL bUsed;
    MI_BOOL bEnable;
    MI_U32 u32CostTimer;
    MI_U32 u32TimeMs;
    MI_S32 s32TimerCnt;
    MI_S32 s32ConsumableCnt;
    void *pUsrData;
};

typedef struct MI_SYS_Timer_RegisterInfo_s MI_SYS_Timer_RegisterInfo_t;

struct MI_SYS_Timer_Info_s
{
    MI_BOOL bTimerInit;
    sstar_timer_handle handle;
    MI_BOOL bEnable;
    MI_U32 u32TriggerInterval;
    MI_SYS_Timer_RegisterInfo_t stHwTimerRegisterInfo[16];
};

typedef struct MI_SYS_Timer_Info_s MI_SYS_Timer_Info_t;

MI_S32 MI_SYS_Timer_Register(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 (*hw_timer)(void *), void *pUsrData, MI_U32 u32TimeMs, void **pHwTimerHandle);

MI_S32 MI_SYS_Timer_Enable(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle);

MI_S32 MI_SYS_Timer_Disable(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle);

MI_S32 MI_SYS_Timer_Mod(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle, MI_U32 u32TimeMs, MI_S32 s32TimerCnt);

MI_S32 MI_SYS_Timer_UnRegister(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle);

#endif
