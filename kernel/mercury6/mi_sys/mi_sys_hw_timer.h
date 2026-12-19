#ifndef _MI_SYS_HW_TIMER_H_
#define _MI_SYS_HW_TIMER_H_

#include "mi_common_datatype.h"
#include "mi_sys_internal.h"

struct MI_SYS_HwTimerRegisterInfo_s
{
    MI_SYS_DRV_HANDLE miSysDrvHandle;
    MI_S32 (*hw_timer)(void *);
    MI_BOOL bUsed;
    MI_BOOL bEnable;
    MI_U32 u32CostTimer;
    MI_U32 u32TimeMs;
    void *pUsrData;
};

typedef struct MI_SYS_HwTimerRegisterInfo_s MI_SYS_HwTimerRegisterInfo_t;

struct MI_SYS_HwTimerInfo_s
{
    MI_BOOL bTimerInit;
    MI_U64 base;
    int irq;
    MI_BOOL bEnable;
    MI_U32 u32TriggerInterval;
    MI_SYS_HwTimerRegisterInfo_t stHwTimerRegisterInfo[16];
};

typedef struct MI_SYS_HwTimerInfo_s MI_SYS_HwTimerInfo_t;

MI_S32 MI_SYS_IMPL_RegisterHwTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 (*hw_timer)(void *), void *pUsrData, MI_U32 u32TimeMs, void **pHwTimerHandle);

MI_S32 MI_SYS_IMPL_EnableTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle);

MI_S32 MI_SYS_IMPL_DisableTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle);

MI_S32 MI_SYS_IMPL_ModTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle, MI_U32 u32TimeMs);

MI_S32 MI_SYS_IMPL_UnRegisterHwTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle);

#endif
