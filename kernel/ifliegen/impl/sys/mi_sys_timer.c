#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_print.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_timer.h"
#include "sys_macros.h"

#define MI_SYS_HW_TIMER_MAX_NUM 16

CamOsTsem_t                 gp_miHwTimerTsem;
CamOsSpinlock_t             gp_miHwTimerSpinlock;
static MI_SYS_TIMER_Info_t *gp_stHwTimerInfo;

static void _MI_SYS_TIMER_IrqHandler(void *data)
{
    int i;

    for (i = 0; i < MI_SYS_HW_TIMER_MAX_NUM; i++)
    {
        CamOsSpinLock(&gp_miHwTimerSpinlock);
        if (gp_stHwTimerInfo && gp_stHwTimerInfo->stHwTimerRegisterInfo[i].bUsed && gp_stHwTimerInfo->stHwTimerRegisterInfo[i].bEnable)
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
                gp_stHwTimerInfo->stHwTimerRegisterInfo[i].pHwTimer(
                    gp_stHwTimerInfo->stHwTimerRegisterInfo[i].pUsrData);
            }
        }
        CamOsSpinUnlock(&gp_miHwTimerSpinlock);
    }
}

MI_S32 MI_SYS_TIMER_Register(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 (*hw_timer)(void *), void *pUsrData,
                             MI_U32 u32TimeMs, void **pHwTimerHandle)
{
    int    i;
    int    index      = -1;
    MI_S32 s32Ret     = MI_SUCCESS;
    MI_U32 u32LineNum = 70;
    int    idle;

    CamOsTsemDown(&gp_miHwTimerTsem);
    if (!gp_stHwTimerInfo)
    {
        gp_stHwTimerInfo = CamOsMemAlloc(sizeof(MI_SYS_TIMER_Info_t));
        if (!gp_stHwTimerInfo)
        {
            CamOsTsemUp(&gp_miHwTimerTsem);
            return MI_ERR_SYS_NOMEM;
        }
        CamOsMemset(gp_stHwTimerInfo, 0, sizeof(MI_SYS_TIMER_Info_t));
        idle = drv_timer_find_idle();
        if (idle >= 0 && idle < drv_timer_device_count())
        {
            gp_stHwTimerInfo->handle = drv_timer_register(idle, 1, _MI_SYS_TIMER_IrqHandler, NULL);
        }
        if (!gp_stHwTimerInfo->handle)
        {
            CamOsMemRelease(gp_stHwTimerInfo);
            gp_stHwTimerInfo = NULL;
            CamOsTsemUp(&gp_miHwTimerTsem);
            return MI_ERR_SYS_FAILED;
        }
    }

    CamOsSpinLockIrqSave(&gp_miHwTimerSpinlock);
    for (i = 0; i < MI_SYS_HW_TIMER_MAX_NUM; i++)
    {
        if (gp_stHwTimerInfo->stHwTimerRegisterInfo[i].bUsed)
        {
            if (gp_stHwTimerInfo->stHwTimerRegisterInfo[i].miSysDrvHandle == miSysDrvHandle
                && gp_stHwTimerInfo->stHwTimerRegisterInfo[i].pHwTimer == hw_timer
                && gp_stHwTimerInfo->stHwTimerRegisterInfo[i].pUsrData == pUsrData)
            {
                u32LineNum = 108;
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
        u32LineNum = 120;
        s32Ret     = MI_ERR_SYS_FAILED;
        goto exit;
    }

    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].bUsed            = TRUE;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].miSysDrvHandle   = miSysDrvHandle;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].pHwTimer         = hw_timer;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].u32TimeMs        = u32TimeMs;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].s32TimerCnt      = 0;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].s32ConsumableCnt = -1;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].pUsrData         = pUsrData;
    *pHwTimerHandle = &gp_stHwTimerInfo->stHwTimerRegisterInfo[index];

exit:
    CamOsSpinUnlockIrqRestore(&gp_miHwTimerSpinlock);
    CamOsTsemUp(&gp_miHwTimerTsem);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_WRN(138, "s32Ret = %d line_num %d\n", s32Ret, u32LineNum);
    }
    return s32Ret;
}

MI_S32 MI_SYS_TIMER_Mod(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle, MI_U32 u32TimeMs, MI_S32 s32TimerCnt)
{
    MI_SYS_TIMER_RegisterInfo_t *pstHwTimerReigsterInfo = (MI_SYS_TIMER_RegisterInfo_t *)pHwTimerHandle;

    MI_SYS_BUG_ON(150, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);

    CamOsSpinLockIrqSave(&gp_miHwTimerSpinlock);
    pstHwTimerReigsterInfo->u32TimeMs        = u32TimeMs;
    pstHwTimerReigsterInfo->s32TimerCnt      = s32TimerCnt;
    pstHwTimerReigsterInfo->s32ConsumableCnt = s32TimerCnt;
    CamOsSpinUnlockIrqRestore(&gp_miHwTimerSpinlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_TIMER_Enable(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    MI_SYS_TIMER_RegisterInfo_t *pstHwTimerReigsterInfo = (MI_SYS_TIMER_RegisterInfo_t *)pHwTimerHandle;

    MI_SYS_BUG_ON(164, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);

    CamOsSpinLockIrqSave(&gp_miHwTimerSpinlock);
    if (!pstHwTimerReigsterInfo->bEnable && pstHwTimerReigsterInfo->s32TimerCnt)
    {
        pstHwTimerReigsterInfo->s32ConsumableCnt = pstHwTimerReigsterInfo->s32TimerCnt;
    }
    pstHwTimerReigsterInfo->bEnable = TRUE;
    if (!gp_stHwTimerInfo->bEnable)
    {
        gp_stHwTimerInfo->bEnable = TRUE;
        CamOsSpinUnlockIrqRestore(&gp_miHwTimerSpinlock);
        drv_timer_start(gp_stHwTimerInfo->handle, 1);
        return MI_SUCCESS;
    }
    CamOsSpinUnlockIrqRestore(&gp_miHwTimerSpinlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_TIMER_Disable(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    int                          i;
    MI_SYS_TIMER_RegisterInfo_t *pstHwTimerReigsterInfo = (MI_SYS_TIMER_RegisterInfo_t *)pHwTimerHandle;

    MI_SYS_BUG_ON(197, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);

    CamOsSpinLockIrqSave(&gp_miHwTimerSpinlock);
    pstHwTimerReigsterInfo->bEnable          = FALSE;
    pstHwTimerReigsterInfo->u32CostTimer     = 0;
    pstHwTimerReigsterInfo->s32ConsumableCnt = 0;
    if (gp_stHwTimerInfo->bEnable)
    {
        for (i = 0; i < MI_SYS_HW_TIMER_MAX_NUM; i++)
        {
            if (gp_stHwTimerInfo->stHwTimerRegisterInfo[i].bEnable)
            {
                CamOsSpinUnlockIrqRestore(&gp_miHwTimerSpinlock);
                return MI_SUCCESS;
            }
        }
        gp_stHwTimerInfo->bEnable = FALSE;
        CamOsSpinUnlockIrqRestore(&gp_miHwTimerSpinlock);
        drv_timer_stop(gp_stHwTimerInfo->handle);
        return MI_SUCCESS;
    }
    CamOsSpinUnlockIrqRestore(&gp_miHwTimerSpinlock);
    return MI_SUCCESS;
}

static void _MI_SYS_TIMER_DeInit(void)
{
    drv_timer_unregister(gp_stHwTimerInfo->handle);
    CamOsSpinLockIrqSave(&gp_miHwTimerSpinlock);
    CamOsMemRelease(gp_stHwTimerInfo);
    gp_stHwTimerInfo = NULL;
    CamOsSpinUnlockIrqRestore(&gp_miHwTimerSpinlock);
}

MI_S32 MI_SYS_TIMER_UnRegister(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    int                          i;
    MI_SYS_TIMER_RegisterInfo_t *pstHwTimerReigsterInfo = (MI_SYS_TIMER_RegisterInfo_t *)pHwTimerHandle;

    MI_SYS_BUG_ON(239, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);

    CamOsTsemDown(&gp_miHwTimerTsem);
    CamOsSpinLockIrqSave(&gp_miHwTimerSpinlock);
    CamOsMemset(pstHwTimerReigsterInfo, 0, sizeof(MI_SYS_TIMER_RegisterInfo_t));
    for (i = 0; i < MI_SYS_HW_TIMER_MAX_NUM; i++)
    {
        if (gp_stHwTimerInfo->stHwTimerRegisterInfo[i].bUsed)
        {
            CamOsSpinUnlockIrqRestore(&gp_miHwTimerSpinlock);
            CamOsTsemUp(&gp_miHwTimerTsem);
            return MI_SUCCESS;
        }
    }
    CamOsSpinUnlockIrqRestore(&gp_miHwTimerSpinlock);

    _MI_SYS_TIMER_DeInit();
    CamOsTsemUp(&gp_miHwTimerTsem);
    return MI_SUCCESS;
}

void MI_SYS_TIMER_Deinit(void)
{
    if (gp_stHwTimerInfo)
    {
        _MI_SYS_TIMER_DeInit();
    }
    CamOsSpinDeinit(&gp_miHwTimerSpinlock);
    CamOsTsemDeinit(&gp_miHwTimerTsem);
}
