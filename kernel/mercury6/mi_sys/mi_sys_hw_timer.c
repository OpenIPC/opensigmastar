#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/interrupt.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>

#include "ms_platform.h"
#include "cam_sysfs.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_hw_timer.h"
#include "mi_sys_debug.h"

#define MI_SYS_HW_TIMER_MAX_NUM 16
CamOsSpinlock_t g_miSysspinlock_hw_timer;
static MI_SYS_HwTimerInfo_t *g_pstHwTimerInfo;
CamOsTsem_t g_miSysTsem_hw_timer;

static irqreturn_t _MI_SYS_HwTimerIrqHandler(int irq, void *data)
{
    int i;

    for (i = 0; i < MI_SYS_HW_TIMER_MAX_NUM; i++)
    {
        CamOsSpinLock(&g_miSysspinlock_hw_timer);
        if (g_pstHwTimerInfo->stHwTimerRegisterInfo[i].bUsed && g_pstHwTimerInfo->stHwTimerRegisterInfo[i].bEnable)
        {
            g_pstHwTimerInfo->stHwTimerRegisterInfo[i].u32CostTimer++;
            if (g_pstHwTimerInfo->stHwTimerRegisterInfo[i].u32CostTimer >= g_pstHwTimerInfo->stHwTimerRegisterInfo[i].u32TimeMs)
            {
                g_pstHwTimerInfo->stHwTimerRegisterInfo[i].u32CostTimer = 0;
                g_pstHwTimerInfo->stHwTimerRegisterInfo[i].hw_timer(g_pstHwTimerInfo->stHwTimerRegisterInfo[i].pUsrData);
            }
        }
        CamOsSpinUnlock(&g_miSysspinlock_hw_timer);
    }

    return IRQ_HANDLED;
}
MI_S32 _MI_SYS_IMPL_InitHwTimer(void)
{
    struct device_node *pDevNode;
    struct platform_device *pDev;
    struct resource *pResource;
    MI_S32 s32Ret;
    MI_U32 u32TimerIndex = 0;
    pDevNode = of_find_compatible_node(NULL, NULL, "sstar,timer");
    if (!pDevNode)
    {
        DBG_ERR(__LINE__, "of_find_compatible_node failed.\n");
        return E_MI_ERR_FAILED;
    }

    pDev = of_find_device_by_node(pDevNode);
    if (!pDev)
    {
        DBG_ERR(__LINE__, "of_find_device_by_node failed.\n");
        return E_MI_ERR_FAILED;
    }

    do
    {
        pResource = CamPlatformGetResource(pDev, IORESOURCE_MEM, u32TimerIndex);
        if (!pResource)
        {
            DBG_ERR(__LINE__, "u32TimerIndex[%d].\n", u32TimerIndex);
            DBG_ERR(__LINE__, "CamPlatformGetResource failed.\n");
            return E_MI_ERR_FAILED;
        }

        if (!pResource->start)
        {
            DBG_ERR(__LINE__, "u32TimerIndex[%d].\n", u32TimerIndex);
            DBG_ERR(__LINE__, "resource start address[%lld] failed.\n", g_pstHwTimerInfo->base);
            return E_MI_ERR_FAILED;
        }

        g_pstHwTimerInfo->base = pResource->start;
        g_pstHwTimerInfo->irq = CamIrqOfParseAndMap(pDevNode, u32TimerIndex);
        if (g_pstHwTimerInfo->irq)
        {
            s32Ret = request_irq(g_pstHwTimerInfo->irq, _MI_SYS_HwTimerIrqHandler, IRQF_SHARED, "sys-hwtimer-handler",
                                 g_pstHwTimerInfo);
            if (s32Ret == 0)
            {
                g_pstHwTimerInfo->bTimerInit = TRUE;
                break;
            }
        }
    } while (++u32TimerIndex);

    if (!g_pstHwTimerInfo->bTimerInit)
        return E_MI_ERR_FAILED;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_RegisterHwTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 (*hw_timer)(void *), void *pUsrData, MI_U32 u32TimeMs, void **pHwTimerHandle)
{
    int i;
    int index = -1;
    MI_S32 s32Ret = MI_SUCCESS;







    MI_U32 u32LineNum = __LINE__;

    CamOsTsemDown(&g_miSysTsem_hw_timer);
    if (!g_pstHwTimerInfo)
    {
        g_pstHwTimerInfo = CamOsMemAlloc(sizeof(MI_SYS_HwTimerInfo_t));
        if (!g_pstHwTimerInfo)
        {
            CamOsTsemUp(&g_miSysTsem_hw_timer);
            return E_MI_ERR_NOMEM;
        }
        memset(g_pstHwTimerInfo, 0, sizeof(MI_SYS_HwTimerInfo_t));
        _MI_SYS_IMPL_InitHwTimer();
    }

    CamOsSpinLockIrqSave(&g_miSysspinlock_hw_timer);
    for (i = 0; i < MI_SYS_HW_TIMER_MAX_NUM; i++)
    {
        if (g_pstHwTimerInfo->stHwTimerRegisterInfo[i].bUsed)
        {
            if (g_pstHwTimerInfo->stHwTimerRegisterInfo[i].miSysDrvHandle == miSysDrvHandle
                && g_pstHwTimerInfo->stHwTimerRegisterInfo[i].hw_timer == hw_timer
                && g_pstHwTimerInfo->stHwTimerRegisterInfo[i].pUsrData == pUsrData)
            {
                u32LineNum = __LINE__;
                s32Ret = E_MI_ERR_BUSY;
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
        u32LineNum = __LINE__;
        s32Ret = E_MI_ERR_FAILED;
        goto exit;
    }

    g_pstHwTimerInfo->stHwTimerRegisterInfo[index].bUsed = TRUE;
    g_pstHwTimerInfo->stHwTimerRegisterInfo[index].miSysDrvHandle = miSysDrvHandle;
    g_pstHwTimerInfo->stHwTimerRegisterInfo[index].hw_timer = hw_timer;
    g_pstHwTimerInfo->stHwTimerRegisterInfo[index].u32TimeMs = u32TimeMs;
    g_pstHwTimerInfo->stHwTimerRegisterInfo[index].pUsrData = pUsrData;

    *pHwTimerHandle = &g_pstHwTimerInfo->stHwTimerRegisterInfo[index];
exit:
    CamOsSpinUnlockIrqRestore(&g_miSysspinlock_hw_timer);
    CamOsTsemUp(&g_miSysTsem_hw_timer);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_WRN(__LINE__, "s32Ret = %d line_num %d\n", s32Ret, u32LineNum);
    }

    return s32Ret;
}
MI_S32 MI_SYS_IMPL_ModTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle, MI_U32 u32TimeMs)
{
    MI_SYS_HwTimerRegisterInfo_t *pstHwTimerReigsterInfo = (MI_SYS_HwTimerRegisterInfo_t *)pHwTimerHandle;
    MI_SYS_BUG_ON(__LINE__, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);

    CamOsSpinLockIrqSave(&g_miSysspinlock_hw_timer);
    pstHwTimerReigsterInfo->u32TimeMs = u32TimeMs;
    CamOsSpinUnlockIrqRestore(&g_miSysspinlock_hw_timer);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    MI_SYS_HwTimerRegisterInfo_t *pstHwTimerReigsterInfo = (MI_SYS_HwTimerRegisterInfo_t *)pHwTimerHandle;
    MI_SYS_BUG_ON(__LINE__, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);

    CamOsSpinLockIrqSave(&g_miSysspinlock_hw_timer);
    pstHwTimerReigsterInfo->bEnable = TRUE;

    if (!g_pstHwTimerInfo->bEnable)
    {
        unsigned int max_count = 12000;

        OUTREG16(GET_REG_ADDR(g_pstHwTimerInfo->base, 0x3), max_count >> 16);
        OUTREG16(GET_REG_ADDR(g_pstHwTimerInfo->base, 0x2), max_count & 0xFFFF);

        SETREG16(GET_REG_ADDR(g_pstHwTimerInfo->base, 0x6), 0);
        SETREG16(GET_REG_ADDR(g_pstHwTimerInfo->base, 0x0), 0x0101);
        g_pstHwTimerInfo->bEnable = TRUE;
    }
    CamOsSpinUnlockIrqRestore(&g_miSysspinlock_hw_timer);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    int i;
    MI_SYS_HwTimerRegisterInfo_t *pstHwTimerReigsterInfo = (MI_SYS_HwTimerRegisterInfo_t *)pHwTimerHandle;

    MI_SYS_BUG_ON(__LINE__, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);
    CamOsSpinLockIrqSave(&g_miSysspinlock_hw_timer);
    pstHwTimerReigsterInfo->bEnable = FALSE;

    if (g_pstHwTimerInfo->bEnable)
    {
        for (i = 0; i < MI_SYS_HW_TIMER_MAX_NUM; i++)
        {
            if (g_pstHwTimerInfo->stHwTimerRegisterInfo[i].bEnable)
            {
                CamOsSpinUnlockIrqRestore(&g_miSysspinlock_hw_timer);
                return MI_SUCCESS;
            }
        }

        CLRREG16(GET_REG_ADDR(g_pstHwTimerInfo->base, 0x0), 0x0101);
        g_pstHwTimerInfo->bEnable = FALSE;
    }
    CamOsSpinUnlockIrqRestore(&g_miSysspinlock_hw_timer);

    return MI_SUCCESS;
}
MI_S32 MI_SYS_IMPL_UnRegisterHwTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    int i;
    MI_BOOL bUsed = FALSE;
    MI_SYS_HwTimerRegisterInfo_t *pstHwTimerReigsterInfo = (MI_SYS_HwTimerRegisterInfo_t *)pHwTimerHandle;
    MI_SYS_BUG_ON(__LINE__, pstHwTimerReigsterInfo->miSysDrvHandle != miSysDrvHandle || !pstHwTimerReigsterInfo->bUsed);

    CamOsTsemDown(&g_miSysTsem_hw_timer);
    CamOsSpinLockIrqSave(&g_miSysspinlock_hw_timer);
    memset(pstHwTimerReigsterInfo, 0, sizeof(MI_SYS_HwTimerRegisterInfo_t));
    for (i = 0; i < MI_SYS_HW_TIMER_MAX_NUM; i++)
        bUsed |= g_pstHwTimerInfo->stHwTimerRegisterInfo[i].bUsed;
    if (!bUsed && g_pstHwTimerInfo->bEnable)
    {
        CLRREG16(GET_REG_ADDR(g_pstHwTimerInfo->base, 0x0), 0x0101);
        g_pstHwTimerInfo->bEnable = FALSE;
    }
    CamOsSpinUnlockIrqRestore(&g_miSysspinlock_hw_timer);

    if (!bUsed)
    {
        if (g_pstHwTimerInfo->bTimerInit)
            free_irq(g_pstHwTimerInfo->irq, g_pstHwTimerInfo);
        CamOsMemRelease(g_pstHwTimerInfo);
        g_pstHwTimerInfo = NULL;
    }
    CamOsTsemUp(&g_miSysTsem_hw_timer);

    return MI_SUCCESS;
}
