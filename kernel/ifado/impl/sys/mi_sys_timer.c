#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "hal_common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_local.h"
#include "mi_sys_timer.h"

#define MI_SYS_HW_TIMER_MAX_NUM 16

CamOsTsem_t                 g_miHwTimerTsem;
CamOsSpinlock_t             g_miHwTimerSpinlock;
static MI_SYS_Timer_Info_t *gp_stHwTimerInfo;

void _MI_SYS_Timer_IrqHandler(void *data)
{
    int i;

    for (i = 0; i < MI_SYS_HW_TIMER_MAX_NUM; i++)
    {
        CamOsSpinLock(&g_miHwTimerSpinlock);
        if (!gp_stHwTimerInfo)
        {
            CamOsSpinUnlock(&g_miHwTimerSpinlock);
            return;
        }
        if (gp_stHwTimerInfo->stHwTimerRegisterInfo[i].bUsed && gp_stHwTimerInfo->stHwTimerRegisterInfo[i].bEnable)
        {
            gp_stHwTimerInfo->stHwTimerRegisterInfo[i].u32CostTimer++;
            if (gp_stHwTimerInfo->stHwTimerRegisterInfo[i].u32CostTimer
                    >= gp_stHwTimerInfo->stHwTimerRegisterInfo[i].u32TimeMs
                && gp_stHwTimerInfo->stHwTimerRegisterInfo[i].u32TimeMs
                && gp_stHwTimerInfo->stHwTimerRegisterInfo[i].s32ConsumableCnt)
            {
                gp_stHwTimerInfo->stHwTimerRegisterInfo[i].u32CostTimer = 0;
                if (gp_stHwTimerInfo->stHwTimerRegisterInfo[i].s32ConsumableCnt > 0)
                {
                    gp_stHwTimerInfo->stHwTimerRegisterInfo[i].s32ConsumableCnt--;
                    if (gp_stHwTimerInfo->stHwTimerRegisterInfo[i].s32ConsumableCnt == 0)
                    {
                        gp_stHwTimerInfo->stHwTimerRegisterInfo[i].bEnable      = FALSE;
                        gp_stHwTimerInfo->stHwTimerRegisterInfo[i].u32CostTimer = 0;
                    }
                }
                gp_stHwTimerInfo->stHwTimerRegisterInfo[i].hw_timer(
                    gp_stHwTimerInfo->stHwTimerRegisterInfo[i].pUsrData);
            }
        }
        CamOsSpinUnlock(&g_miHwTimerSpinlock);
    }
}

MI_S32 MI_SYS_Timer_Register(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 (*hw_timer)(void *), void *pUsrData,
                             MI_U32 u32TimeMs, void **pHwTimerHandle)
{
    int    i;
    int    index      = -1;
    MI_S32 s32Ret     = MI_SUCCESS;
    MI_U32 u32LineNum = 70;
    int    idle;

    CamOsTsemDown(&g_miHwTimerTsem);
    if (!gp_stHwTimerInfo)
    {
        gp_stHwTimerInfo = CamOsMemAlloc(sizeof(MI_SYS_Timer_Info_t));
        if (!gp_stHwTimerInfo)
        {
            CamOsTsemUp(&g_miHwTimerTsem);
            return E_MI_ERR_NOMEM;
        }
        CamOsMemset(gp_stHwTimerInfo, 0, sizeof(MI_SYS_Timer_Info_t));
        idle = sstar_timer_find_idle();
        if (idle >= 0 && idle < sstar_timer_device_count())
        {
            gp_stHwTimerInfo->handle = sstar_timer_register(idle, 1, _MI_SYS_Timer_IrqHandler, NULL);
        }
        if (!gp_stHwTimerInfo->handle)
        {
            CamOsMemRelease(gp_stHwTimerInfo);
            gp_stHwTimerInfo = NULL;
            CamOsTsemUp(&g_miHwTimerTsem);
            return E_MI_ERR_FAILED;
        }
    }

    CamOsSpinLockIrqSave(&g_miHwTimerSpinlock);
    for (i = 0; i < MI_SYS_HW_TIMER_MAX_NUM; i++)
    {
        if (gp_stHwTimerInfo->stHwTimerRegisterInfo[i].bUsed)
        {
            if (gp_stHwTimerInfo->stHwTimerRegisterInfo[i].miSysDrvHandle == miSysDrvHandle
                && gp_stHwTimerInfo->stHwTimerRegisterInfo[i].hw_timer == hw_timer
                && gp_stHwTimerInfo->stHwTimerRegisterInfo[i].pUsrData == pUsrData)
            {
                u32LineNum = 107;
                s32Ret     = MI_ERR_SYS_BUSY;
                goto exit;
            }
        }
        else if (index == -1)
        {
            index = i;
        }
    }
    if (index == -1)
    {
        u32LineNum = 119;
        s32Ret     = E_MI_ERR_FAILED;
        goto exit;
    }

    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].bUsed            = TRUE;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].miSysDrvHandle   = miSysDrvHandle;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].hw_timer         = hw_timer;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].u32TimeMs        = u32TimeMs;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].s32TimerCnt      = 0;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].s32ConsumableCnt = -1;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].pUsrData         = pUsrData;
    *pHwTimerHandle = &gp_stHwTimerInfo->stHwTimerRegisterInfo[index];

exit:
    CamOsSpinUnlockIrqRestore(&g_miHwTimerSpinlock);
    CamOsTsemUp(&g_miHwTimerTsem);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_WRN(137, "s32Ret = %d line_num %d\n", s32Ret, u32LineNum);
    }
    return s32Ret;
}

MI_S32 MI_SYS_Timer_Mod(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle, MI_U32 u32TimeMs, MI_S32 s32TimerCnt)
{
    MI_SYS_Timer_RegisterInfo_t *pstHwTimerReigsterInfo = (MI_SYS_Timer_RegisterInfo_t *)pHwTimerHandle;

    MI_SYS_BUG_ON(150, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);

    CamOsSpinLockIrqSave(&g_miHwTimerSpinlock);
    pstHwTimerReigsterInfo->u32TimeMs        = u32TimeMs;
    pstHwTimerReigsterInfo->s32TimerCnt      = s32TimerCnt;
    pstHwTimerReigsterInfo->s32ConsumableCnt = s32TimerCnt;
    CamOsSpinUnlockIrqRestore(&g_miHwTimerSpinlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Timer_Enable(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    MI_SYS_Timer_RegisterInfo_t *pstHwTimerReigsterInfo = (MI_SYS_Timer_RegisterInfo_t *)pHwTimerHandle;

    MI_SYS_BUG_ON(164, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);

    CamOsSpinLockIrqSave(&g_miHwTimerSpinlock);
    if (!pstHwTimerReigsterInfo->bEnable && pstHwTimerReigsterInfo->s32TimerCnt)
    {
        pstHwTimerReigsterInfo->s32ConsumableCnt = pstHwTimerReigsterInfo->s32TimerCnt;
    }
    pstHwTimerReigsterInfo->bEnable = TRUE;
    if (!gp_stHwTimerInfo->bEnable)
    {
        gp_stHwTimerInfo->bEnable = TRUE;
        CamOsSpinUnlockIrqRestore(&g_miHwTimerSpinlock);
        sstar_timer_start(gp_stHwTimerInfo->handle, 1);
        return MI_SUCCESS;
    }
    CamOsSpinUnlockIrqRestore(&g_miHwTimerSpinlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Timer_Disable(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    int                          i;
    MI_SYS_Timer_RegisterInfo_t *pstHwTimerReigsterInfo = (MI_SYS_Timer_RegisterInfo_t *)pHwTimerHandle;

    MI_SYS_BUG_ON(197, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);

    CamOsSpinLockIrqSave(&g_miHwTimerSpinlock);
    pstHwTimerReigsterInfo->bEnable          = FALSE;
    pstHwTimerReigsterInfo->u32CostTimer     = 0;
    pstHwTimerReigsterInfo->s32ConsumableCnt = 0;
    if (gp_stHwTimerInfo->bEnable)
    {
        for (i = 0; i < MI_SYS_HW_TIMER_MAX_NUM; i++)
        {
            if (gp_stHwTimerInfo->stHwTimerRegisterInfo[i].bEnable)
            {
                CamOsSpinUnlockIrqRestore(&g_miHwTimerSpinlock);
                return MI_SUCCESS;
            }
        }
        gp_stHwTimerInfo->bEnable = FALSE;
        CamOsSpinUnlockIrqRestore(&g_miHwTimerSpinlock);
        sstar_timer_stop(gp_stHwTimerInfo->handle);
        return MI_SUCCESS;
    }
    CamOsSpinUnlockIrqRestore(&g_miHwTimerSpinlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Timer_UnRegister(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    int                          i;
    MI_SYS_Timer_RegisterInfo_t *pstHwTimerReigsterInfo = (MI_SYS_Timer_RegisterInfo_t *)pHwTimerHandle;
    MI_SYS_Timer_Info_t *        pstHwTimerInfo;

    MI_SYS_BUG_ON(228, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);

    CamOsTsemDown(&g_miHwTimerTsem);
    CamOsSpinLockIrqSave(&g_miHwTimerSpinlock);
    CamOsMemset(pstHwTimerReigsterInfo, 0, sizeof(MI_SYS_Timer_RegisterInfo_t));
    for (i = 0; i < MI_SYS_HW_TIMER_MAX_NUM; i++)
    {
        if (gp_stHwTimerInfo->stHwTimerRegisterInfo[i].bUsed)
        {
            CamOsSpinUnlockIrqRestore(&g_miHwTimerSpinlock);
            CamOsTsemUp(&g_miHwTimerTsem);
            return MI_SUCCESS;
        }
    }
    pstHwTimerInfo   = gp_stHwTimerInfo;
    gp_stHwTimerInfo = NULL;
    CamOsSpinUnlockIrqRestore(&g_miHwTimerSpinlock);

    sstar_timer_unregister(pstHwTimerInfo->handle);
    CamOsMemRelease(pstHwTimerInfo);
    CamOsTsemUp(&g_miHwTimerTsem);
    return MI_SUCCESS;
}
