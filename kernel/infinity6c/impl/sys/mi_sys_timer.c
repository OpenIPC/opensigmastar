#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/ioport.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>

#include "ms_platform.h"
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_timer.h"
#include "mi_sys_common.h"

#define MI_SYS_HW_TIMER_MAX_NUM 16

CamOsTsem_t                 g_miHwTimerTsem;
CamOsSpinlock_t             g_miHwTimerSpinlock;
static MI_SYS_Timer_Info_t *gp_stHwTimerInfo;

static void _MI_SYS_Timer_IrqHandler(u32 irq, void *data)
{
    int i;

    for (i = 0; i < MI_SYS_HW_TIMER_MAX_NUM; i++)
    {
        CamOsSpinLock(&g_miHwTimerSpinlock);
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

static inline MI_S32 _MI_SYS_Timer_Init(void)
{
    struct device_node *    pDevNode  = NULL;
    struct platform_device *pDev      = NULL;
    struct resource *       pResource = NULL;
    MI_S32                  s32Ret;
    MI_U32                  u32TimerIndex = 0;

    pDevNode = of_find_compatible_node(NULL, NULL, "sstar,timer");
    if (!pDevNode)
    {
        DBG_ERR(83, "of_find_compatible_node failed.\n");
        return E_MI_ERR_FAILED;
    }

    pDev = of_find_device_by_node(pDevNode);
    if (!pDev)
    {
        DBG_ERR(90, "of_find_device_by_node failed.\n");
        return E_MI_ERR_FAILED;
    }

    do
    {
        pResource = CamPlatformGetResource(pDev, IORESOURCE_MEM, u32TimerIndex);
        if (!pResource)
        {
            DBG_ERR(101, "u32TimerIndex[%d].\n", u32TimerIndex);
            DBG_ERR(102, "CamPlatformGetResource failed.\n");
            return E_MI_ERR_FAILED;
        }

        if (!pResource->start)
        {
            DBG_ERR(108, "u32TimerIndex[%d].\n", u32TimerIndex);
            DBG_ERR(109, "resource start address[%lld] failed.\n", gp_stHwTimerInfo->base);
            return E_MI_ERR_FAILED;
        }

        gp_stHwTimerInfo->base = pResource->start;
        gp_stHwTimerInfo->irq  = CamIrqOfParseAndMap(pDevNode, u32TimerIndex);
        if (gp_stHwTimerInfo->irq)
        {
            s32Ret = CamOsIrqRequest(gp_stHwTimerInfo->irq, _MI_SYS_Timer_IrqHandler, "sys-hwtimer-handler",
                                     gp_stHwTimerInfo);
            if (s32Ret == 0)
            {
                gp_stHwTimerInfo->bTimerInit = TRUE;
                return MI_SUCCESS;
            }
        }
    } while (++u32TimerIndex);

    if (!gp_stHwTimerInfo->bTimerInit)
    {
        return E_MI_ERR_FAILED;
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Timer_Register(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 (*hw_timer)(void *), void *pUsrData,
                             MI_U32 u32TimeMs, void **pHwTimerHandle)
{
    int    i;
    int    index      = -1;
    MI_S32 s32Ret     = MI_SUCCESS;
    MI_U32 u32LineNum = 147;

    CamOsTsemDown(&g_miHwTimerTsem);
    if (!gp_stHwTimerInfo)
    {
        gp_stHwTimerInfo = CamOsMemAlloc(sizeof(MI_SYS_Timer_Info_t));
        if (!gp_stHwTimerInfo)
        {
            CamOsTsemUp(&g_miHwTimerTsem);
            return E_MI_ERR_NOMEM;
        }
        memset(gp_stHwTimerInfo, 0, sizeof(MI_SYS_Timer_Info_t));
        s32Ret = _MI_SYS_Timer_Init();
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMemRelease(gp_stHwTimerInfo);
            gp_stHwTimerInfo = NULL;
            CamOsTsemUp(&g_miHwTimerTsem);
            return s32Ret;
        }
    }
    CamOsTsemUp(&g_miHwTimerTsem);

    CamOsSpinLockIrqSave(&g_miHwTimerSpinlock);
    for (i = 0; i < MI_SYS_HW_TIMER_MAX_NUM; i++)
    {
        if (gp_stHwTimerInfo->stHwTimerRegisterInfo[i].bUsed)
        {
            if (gp_stHwTimerInfo->stHwTimerRegisterInfo[i].miSysDrvHandle == miSysDrvHandle
                && gp_stHwTimerInfo->stHwTimerRegisterInfo[i].hw_timer == hw_timer
                && gp_stHwTimerInfo->stHwTimerRegisterInfo[i].pUsrData == pUsrData)
            {
                u32LineNum = 177;
                s32Ret     = E_MI_ERR_BUSY;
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
        u32LineNum = 189;
        s32Ret     = E_MI_ERR_FAILED;
        goto exit;
    }

    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].bUsed            = TRUE;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].miSysDrvHandle   = miSysDrvHandle;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].hw_timer         = hw_timer;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].pUsrData         = pUsrData;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].u32TimeMs        = u32TimeMs;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].s32TimerCnt      = 0;
    gp_stHwTimerInfo->stHwTimerRegisterInfo[index].s32ConsumableCnt = -1;
    *pHwTimerHandle = &gp_stHwTimerInfo->stHwTimerRegisterInfo[index];

exit:
    CamOsSpinUnlockIrqRestore(&g_miHwTimerSpinlock);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_WRN(207, "s32Ret = %d line_num %d\n", s32Ret, u32LineNum);
    }
    return s32Ret;
}

MI_S32 MI_SYS_Timer_Mod(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle, MI_U32 u32TimeMs, MI_S32 s32TimerCnt)
{
    MI_SYS_Timer_RegisterInfo_t *pstHwTimerReigsterInfo = (MI_SYS_Timer_RegisterInfo_t *)pHwTimerHandle;

    MI_SYS_BUG_ON(220, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);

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

    MI_SYS_BUG_ON(234, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);

    CamOsSpinLockIrqSave(&g_miHwTimerSpinlock);
    if (!pstHwTimerReigsterInfo->bEnable && pstHwTimerReigsterInfo->s32TimerCnt)
    {
        pstHwTimerReigsterInfo->s32ConsumableCnt = pstHwTimerReigsterInfo->s32TimerCnt;
    }
    pstHwTimerReigsterInfo->bEnable = TRUE;
    if (!gp_stHwTimerInfo->bEnable)
    {
        unsigned int maxCount = 12000;

        OUTREG16(GET_REG_ADDR(gp_stHwTimerInfo->base, 0x3), maxCount >> 16);
        OUTREG16(GET_REG_ADDR(gp_stHwTimerInfo->base, 0x2), maxCount & 0xFFFF);
        SETREG16(GET_REG_ADDR(gp_stHwTimerInfo->base, 0x6), 0);
        SETREG16(GET_REG_ADDR(gp_stHwTimerInfo->base, 0x0), 0x0101);
        gp_stHwTimerInfo->bEnable = TRUE;
    }
    CamOsSpinUnlockIrqRestore(&g_miHwTimerSpinlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Timer_Disable(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    int                          i;
    MI_SYS_Timer_RegisterInfo_t *pstHwTimerReigsterInfo = (MI_SYS_Timer_RegisterInfo_t *)pHwTimerHandle;

    MI_SYS_BUG_ON(269, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);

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
        SETREG16(GET_REG_ADDR(gp_stHwTimerInfo->base, 0x0), 0x0002);
        gp_stHwTimerInfo->bEnable = FALSE;
    }
    CamOsSpinUnlockIrqRestore(&g_miHwTimerSpinlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Timer_UnRegister(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    int                          i;
    MI_SYS_Timer_RegisterInfo_t *pstHwTimerReigsterInfo = (MI_SYS_Timer_RegisterInfo_t *)pHwTimerHandle;

    MI_SYS_BUG_ON(296, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);

    CamOsSpinLockIrqSave(&g_miHwTimerSpinlock);
    memset(pstHwTimerReigsterInfo, 0, sizeof(MI_SYS_Timer_RegisterInfo_t));
    for (i = 0; i < MI_SYS_HW_TIMER_MAX_NUM; i++)
    {
        if (gp_stHwTimerInfo->stHwTimerRegisterInfo[i].bUsed)
        {
            CamOsSpinUnlockIrqRestore(&g_miHwTimerSpinlock);
            return MI_SUCCESS;
        }
    }
    CamOsSpinUnlockIrqRestore(&g_miHwTimerSpinlock);

    CamOsTsemDown(&g_miHwTimerTsem);
    if (gp_stHwTimerInfo->bTimerInit && gp_stHwTimerInfo->irq)
    {
        CamOsIrqFree(gp_stHwTimerInfo->irq, gp_stHwTimerInfo);
        CamOsMemRelease(gp_stHwTimerInfo);
        gp_stHwTimerInfo = NULL;
    }
    CamOsTsemUp(&g_miHwTimerTsem);
    return MI_SUCCESS;
}
