#include "../../../../common/mhal_common.h"
#include "cam_os_wrapper.h"
#include "../../inc/drv_ge_os.h"
#include "../drv/include/drvGE.h"
#include "../../../hal/mercury6/include/halGE.h"
#include "../drv/include/drvGE_private.h"
#include <linux/err.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/platform_device.h>
#include "cam_clkgen.h"

#ifndef TRUE
#define TRUE                        1
#endif
#ifndef FALSE
#define FALSE                       0
#endif

#define GE_OS_EVENT_GROUP_MAX       4

typedef struct
{
    void (*pfnFunc)(long unsigned int);
} DrvGeOsTimerNotifyFunc_t;

static void _DrvGeOsTimerNotify(long unsigned int nDataAddr);
MS_BOOL DrvGeOsInit(void);
MS_BOOL DrvGeOsCreateTimer(DrvGeOsTimerConfig_t *pTimerCfg);
MS_BOOL DrvGeOsStartTimer(DrvGeOsTimerConfig_t *pTimerCfg);
MS_BOOL DrvGeOsCreateSemaphore(DrvGeOsSemConfig_t *pstSemaphoreCfg, MS_U32 u32InitVal);
MS_BOOL DrvGeOsDestroySemaphore(DrvGeOsSemConfig_t *pstSemaphoreCfg);
void DrvGeOsObtainSemaphore(DrvGeOsSemConfig_t *pstSemaphoreCfg);
void DrvGeOsReleaseSemaphore(DrvGeOsSemConfig_t *pstSemaphoreCfg);
MS_BOOL DrvGeOsCreateMutex(DrvGeOsMutexConfig_t *pstMutexCfg);
MS_BOOL DrvGeOsDestroyMutex(DrvGeOsMutexConfig_t *pstMutexCfg);
MS_BOOL DrvGeOsObtainMutex(DrvGeOsMutexConfig_t *pstMutexCfg);
MS_BOOL DrvGeOsReleaseMutex(DrvGeOsMutexConfig_t *pstMutexCfg);
MS_BOOL DrvGeOsAttachInterrupt(MS_U32 u32IntNum, InterruptCallBack pIntCb);
MS_BOOL DrvGeOsDetachInterrupt(MS_U32 u32IntNum);
MS_BOOL DrvGeOsEnableInterrupt(MS_U32 u32IntNum);
MS_BOOL DrvGeOsDisableInterrupt(MS_U32 u32IntNum);
MS_U32 DrvGeOsDisableAllInterrupts(void);
MS_BOOL DrvGeOsRestoreAllInterrupts(MS_U32 u32OldInterrupts);
MS_BOOL DrvGeOsCreateTask(DrvGeOsTaskConfig_t *pstTaskCfg, TaskEntryCb pTaskEntry, void *pDataPtr, char *pTaskName, MS_BOOL bAuotStart);
MS_BOOL DrvGeOsDestroyTask(DrvGeOsTaskConfig_t *pstTaskCfg);
MS_BOOL DrvGeOsGetMmioBase(MS_U32 *pu32BaseAddr, MS_U32 *pu32BaseSize, DrvGeOsMmioType_e enType);
MS_BOOL DrvGeOsSetDeviceNode(void *pPlatFormDev);
MS_BOOL DrvGeOsSetClkOn(void);
int DrvDeOsSetClk(MS_U32 GE_Clk);
MS_BOOL DrvGeOsSetClkOff(void);
MS_BOOL OSAL_GE_GetMapBase(MS_U32 *VAddr, MS_PHY *puSize);
MS_BOOL OSAL_GE_GetMapBase2(MS_U32 *VAddr, MS_PHY *puSize);
MS_U32 UtopiaInstanceGetPrivate(void *pInstance, void **ppPrivate);
MS_U32 UtopiaInstanceCreate(MS_U32 u32PrivateSize, void **ppInstance);
MS_U32 UtopiaInstanceDelete(void *pInstance);
MS_U32 UtopiaResourceCreate(char *resourceName, MS_U32 u32PrivateSize, void **ppResource);
MS_U32 UtopiaModuleAddResourceEnd(void *pModuleTmp, MS_U32 u32RPoolID);
MS_U32 UtopiaResourceRegister(void *pModuleTmp, void *pResourceTmp, MS_U32 u32RPoolID);
MS_U32 UtopiaModuleAddResourceStart(void *psModuleTmp, MS_U32 u32PoolID);
MS_U32 UtopiaModuleSetSTRPrivate(void *pModule, MS_U32 u32STRPrivateSize);
MS_U32 UtopiaModuleSetupSTRFunctionPtr(void *pModuleTmp, FUtopiaSTR fpSTR);
MS_U32 UtopiaModuleSetupFunctionPtr(void *pModuleTmp, FUtopiaOpen fpOpen, FUtopiaClose fpClose, FUtopiaIOctl fpIoctl);
MS_U32 UtopiaModuleRegister(void *pModuleTmp);
MS_U32 UtopiaModuleCreate(MS_U32 u32ModuleID, MS_U32 u32PrivateSize, void **ppModule);
MS_U32 UtopiaInstanceGetModule(void *pInstance, void **ppModule);
MS_U32 UtopiaOpen(MS_U32 u32ModuleID, void **ppInstanceTmp, MS_U32 u32ModuleVersion, const void *const pAttribute);

UTOPIA_INSTANCE stgGeInstance;

GFX_INSTANT_PRIVATE stgGeInstPriv;

MS_BOOL bGeOsInit = FALSE;

DrvGeOsEventGroupInfoConfig_t _GeOs_EventGroup_Info[GE_OS_EVENT_GROUP_MAX];

struct device_node *gpGeDeviceNode = NULL;

static void _DrvGeOsTimerNotify(long unsigned int nDataAddr)
{
    DrvGeOsTimerConfig_t *pTimerCfg = (DrvGeOsTimerConfig_t *)nDataAddr;
    DrvGeOsTimerNotifyFunc_t stNotify;

    stNotify.pfnFunc = _DrvGeOsTimerNotify;
    CamOsTimerAdd(&pTimerCfg->stTimerCfg, pTimerCfg->u32TimerOut, (void *)pTimerCfg, stNotify.pfnFunc);

    if (pTimerCfg->pfnFunc)
    {
        pTimerCfg->pfnFunc(0, 0);
    }
}

MS_BOOL DrvGeOsInit(void)
{
    MS_U32 u32I;

    if (bGeOsInit == FALSE)
    {
        for (u32I = 0; u32I < GE_OS_EVENT_GROUP_MAX; u32I++)
        {
            _GeOs_EventGroup_Info[u32I].bUsed = FALSE;
        }

        bGeOsInit = TRUE;
    }

    return TRUE;
}

MS_BOOL DrvGeOsCreateTimer(DrvGeOsTimerConfig_t *pTimerCfg)
{
    MS_BOOL bRet = TRUE;
    DrvGeOsTimerNotifyFunc_t stNotify;

    stNotify.pfnFunc = _DrvGeOsTimerNotify;

    if (CamOsTimerInit(&pTimerCfg->stTimerCfg) == CAM_OS_OK)
    {
        if (CamOsTimerAdd(&pTimerCfg->stTimerCfg, pTimerCfg->u32TimerOut, (void *)pTimerCfg, stNotify.pfnFunc) == CAM_OS_OK)
        {
            pTimerCfg->s32Id = 1;
        }
        else
        {
            pTimerCfg->s32Id = 0;
            bRet = FALSE;
            CamOsPrintf("\033[1;31m%s %d, TimerAdd Fail\n\033[m", __FUNCTION__, 185);
        }
    }
    else
    {
        pTimerCfg->s32Id = -1;
        bRet = FALSE;
        CamOsPrintf("\033[1;31m%s %d, TimerInit Fail\n\033[m", __FUNCTION__, 192);
    }

    return bRet;
}

MS_BOOL DrvGeOsStartTimer(DrvGeOsTimerConfig_t *pTimerCfg)
{
    DrvGeOsTimerNotifyFunc_t stNotify;

    stNotify.pfnFunc = _DrvGeOsTimerNotify;

    if (CamOsTimerAdd(&pTimerCfg->stTimerCfg, pTimerCfg->u32TimerOut, (void *)pTimerCfg, stNotify.pfnFunc) == CAM_OS_OK)
    {
        return TRUE;
    }
    else
    {
        CamOsPrintf("\033[1;31m%s %d, TimerAdd Fail\n\033[m", __FUNCTION__, 209);
        return FALSE;
    }
}

MS_BOOL DrvGeOsCreateSemaphore(DrvGeOsSemConfig_t *pstSemaphoreCfg, MS_U32 u32InitVal)
{
    MS_BOOL bRet;

    if (CamOsTsemInit(&pstSemaphoreCfg->stSemCfg, u32InitVal) == CAM_OS_OK)
    {
        pstSemaphoreCfg->s32Id = 1;
        bRet = TRUE;
    }
    else
    {
        pstSemaphoreCfg->s32Id = -1;
        bRet = FALSE;
        CamOsPrintf("\033[1;31m%s %d, Semaphore Create Fail\n\033[m", __FUNCTION__, 227);
    }

    return bRet;
}

MS_BOOL DrvGeOsDestroySemaphore(DrvGeOsSemConfig_t *pstSemaphoreCfg)
{
    MS_BOOL bRet;

    if (CamOsTsemDeinit(&pstSemaphoreCfg->stSemCfg) == CAM_OS_OK)
    {
        pstSemaphoreCfg->s32Id = -1;
        bRet = TRUE;
    }
    else
    {
        bRet = FALSE;
        CamOsPrintf("\033[1;31m%s %d, Semaphore Destroy Fail\n\033[m", __FUNCTION__, 244);
    }

    return bRet;
}

void DrvGeOsObtainSemaphore(DrvGeOsSemConfig_t *pstSemaphoreCfg)
{
    CamOsTsemDown(&pstSemaphoreCfg->stSemCfg);
}

void DrvGeOsReleaseSemaphore(DrvGeOsSemConfig_t *pstSemaphoreCfg)
{
    CamOsTsemUp(&pstSemaphoreCfg->stSemCfg);
}

MS_BOOL DrvGeOsCreateMutex(DrvGeOsMutexConfig_t *pstMutexCfg)
{
    MS_BOOL bRet;

    if (CamOsMutexInit(&pstMutexCfg->stMutxCfg) == CAM_OS_OK)
    {
        pstMutexCfg->s32Id = 1;
        bRet = TRUE;
    }
    else
    {
        pstMutexCfg->s32Id = -1;
        CamOsPrintf("\033[1;31m%s %d, MutexCreate Fail\n\033[m", __FUNCTION__, 274);
        bRet = FALSE;
    }

    return bRet;
}

MS_BOOL DrvGeOsDestroyMutex(DrvGeOsMutexConfig_t *pstMutexCfg)
{
    MS_BOOL bRet;

    if (CamOsMutexDestroy(&pstMutexCfg->stMutxCfg) == CAM_OS_OK)
    {
        pstMutexCfg->s32Id = -1;
        bRet = TRUE;
    }
    else
    {
        CamOsPrintf("\033[1;31m%s %d, Mutex Destroy Fail\n\033[m", __FUNCTION__, 291);
        bRet = FALSE;
    }

    return bRet;
}

MS_BOOL DrvGeOsObtainMutex(DrvGeOsMutexConfig_t *pstMutexCfg)
{
    if (CamOsMutexLock(&pstMutexCfg->stMutxCfg) == CAM_OS_OK)
    {
        return TRUE;
    }
    else
    {
        CamOsPrintf("\033[1;31m%s %d, Mutex Lock Fail\n\033[m", __FUNCTION__, 306);
        return FALSE;
    }
}

MS_BOOL DrvGeOsReleaseMutex(DrvGeOsMutexConfig_t *pstMutexCfg)
{
    if (CamOsMutexUnlock(&pstMutexCfg->stMutxCfg) == CAM_OS_OK)
    {
        return TRUE;
    }
    else
    {
        CamOsPrintf("\033[1;31m%s %d, Mutex UnLock Fail\n\033[m", __FUNCTION__, 321);
        return FALSE;
    }
}

MS_BOOL DrvGeOsAttachInterrupt(MS_U32 u32IntNum, InterruptCallBack pIntCb)
{
    return TRUE;
}

MS_BOOL DrvGeOsDetachInterrupt(MS_U32 u32IntNum)
{
    return TRUE;
}

MS_BOOL DrvGeOsEnableInterrupt(MS_U32 u32IntNum)
{
    return TRUE;
}

MS_BOOL DrvGeOsDisableInterrupt(MS_U32 u32IntNum)
{
    return TRUE;
}

MS_U32 DrvGeOsDisableAllInterrupts(void)
{
    return 0;
}

MS_BOOL DrvGeOsRestoreAllInterrupts(MS_U32 u32OldInterrupts)
{
    return TRUE;
}

MS_BOOL DrvGeOsCreateTask(DrvGeOsTaskConfig_t *pstTaskCfg, TaskEntryCb pTaskEntry, void *pDataPtr, char *pTaskName, MS_BOOL bAuotStart)
{
    CamOsThreadAttrb_t stThreadAttrCfg = {0};
    MS_BOOL bRet = TRUE;

    stThreadAttrCfg.nPriority = 50;
    stThreadAttrCfg.nStackSize = 0;
    stThreadAttrCfg.szName = pTaskName;

    if (CamOsThreadCreate(&pstTaskCfg->stThreadCfg, &stThreadAttrCfg, pTaskEntry, pDataPtr) == CAM_OS_OK)
    {
        if (bAuotStart)
        {
            if (CamOsThreadWakeUp(pstTaskCfg->stThreadCfg) == CAM_OS_OK)
            {
                pstTaskCfg->s32Id = 1;
                bRet = TRUE;
            }
            else
            {
                pstTaskCfg->s32Id = -1;
                CamOsPrintf("\033[1;31m%s %d, CamOsThreadWakeUp Fail\n\033[m", __FUNCTION__, 381);
                bRet = FALSE;
            }
        }
    }
    else
    {
        pstTaskCfg->s32Id = -1;
        bRet = FALSE;
        CamOsPrintf("\033[1;31m%s %d, CamOsThreadCreate Fail\n\033[m", __FUNCTION__, 389);
    }

    return bRet;
}

MS_BOOL DrvGeOsDestroyTask(DrvGeOsTaskConfig_t *pstTaskCfg)
{
    if (CamOsThreadStop(pstTaskCfg->stThreadCfg) == CAM_OS_OK)
    {
        pstTaskCfg->s32Id = -1;
        return TRUE;
    }
    else
    {
        CamOsPrintf("\033[1;31m%s %d, CamOsThreadStop Fail\n\033[m", __FUNCTION__, 404);
        return FALSE;
    }
}

MS_BOOL DrvGeOsGetMmioBase(MS_U32 *pu32BaseAddr, MS_U32 *pu32BaseSize, DrvGeOsMmioType_e enType)
{
    MS_BOOL bRet = TRUE;

    switch (enType)
    {
        case E_GE_OS_MMIO_PM:
            *pu32BaseAddr = 0xFD000000;
            *pu32BaseSize = 0x00400000;
            break;

        case E_GE_OS_MMIO_NONEPM:
            *pu32BaseAddr = 0xFD200000;
            *pu32BaseSize = 0x00200000;
            break;

        default:
            break;
    }

    return bRet;
}

MS_BOOL DrvGeOsSetDeviceNode(void *pPlatFormDev)
{
    gpGeDeviceNode = ((struct platform_device *)pPlatFormDev)->dev.of_node;

    if (gpGeDeviceNode)
    {
        return TRUE;
    }

    return FALSE;
}

MS_BOOL DrvGeOsSetClkOn(void)
{
    MS_BOOL bRet = TRUE;
    u32 num_parents, idx;
    struct clk **ge_clks;
    struct clk_hw *hw_parent;

    if (gpGeDeviceNode)
    {
        num_parents = CamOfClkGetParentCount(gpGeDeviceNode);

        CamOsPrintf("\033[1;31m%s %d num_parents:%d\n\033[m", __FUNCTION__, 590, num_parents);
        if (num_parents > 0)
        {
            ge_clks = CamOsMemAlloc((sizeof(struct clk *) * num_parents));

            if (ge_clks == NULL)
            {
                CamOsPrintf("\033[1;31m%s %d Alloc ge_clks is NULL\n\033[m", __FUNCTION__, 597);
                return FALSE;
            }

            for (idx = 0; idx < num_parents; idx++)
            {
                ge_clks[idx] = of_clk_get(gpGeDeviceNode, idx);
                if (IS_ERR(ge_clks[idx]))
                {
                    CamOsPrintf("\033[1;31m%s %d, Fail to get [Ge] %s\n\033[m", __FUNCTION__, 607, CamOfClkGetParentName(gpGeDeviceNode, idx));
                    CamOsMemRelease(ge_clks);
                    return FALSE;
                }

                hw_parent = CamClkGetParentByIndex(__CamClkGetHw(ge_clks[idx]), 0);
                CamClkSetParent(ge_clks[idx], hw_parent->clk);

                CamClkPrepareEnable(ge_clks[idx]);
                clk_put(ge_clks[idx]);
            }
            CamOsMemRelease(ge_clks);
        }
        else
        {
            bRet = FALSE;
        }
    }
    else
    {
        bRet = FALSE;
    }

    return bRet;
}

int DrvDeOsSetClk(MS_U32 GE_Clk)
{
    int ret = 0;
    int num_parents, i;
    struct clk **Ge_clks;
    struct clk_hw *hw_parent;

    if (gpGeDeviceNode)
    {
        num_parents = CamOfClkGetParentCount(gpGeDeviceNode);
        if (num_parents < 0)
        {
            printk("[%s] Fail to get parent count! Error Number : %d\n", __func__, num_parents);
            return ret;
        }

        Ge_clks = CamOsMemAlloc(num_parents * sizeof(*Ge_clks));
        if (!Ge_clks)
        {
            return ret;
        }

        for (i = 0; i < num_parents; i++)
        {
            Ge_clks[i] = of_clk_get(gpGeDeviceNode, i);
            if (IS_ERR(Ge_clks[i]))
            {
                printk("[%s] Fail to get clk!\n", __func__);
                continue;
            }

            if (GE_Clk == 0)
            {
                hw_parent = CamClkGetParentByIndex(__CamClkGetHw(Ge_clks[i]), 0);
                CamClkSetParent(Ge_clks[i], hw_parent->clk);
            }
            else
            {
                CamClkSetRate(Ge_clks[i], GE_Clk);
            }

            CamClkPrepareEnable(Ge_clks[i]);
            clk_put(Ge_clks[i]);
        }
        CamOsMemRelease(Ge_clks);
    }

    return ret;
}

MS_BOOL DrvGeOsSetClkOff(void)
{
    MS_BOOL bRet = FALSE;
    u32 num_parents = 0, idx;
    struct clk **ge_clks;

    if (gpGeDeviceNode)
    {
        num_parents = CamOfClkGetParentCount(gpGeDeviceNode);
        if (num_parents > 0)
        {
            ge_clks = CamOsMemAlloc((sizeof(struct clk *) * num_parents));

            if (ge_clks == NULL)
            {
                CamOsPrintf("\033[1;31m%s %d Alloc ge_clks is NULL\n\033[m", __FUNCTION__, 750);
                return FALSE;
            }

            for (idx = 0; idx < num_parents; idx++)
            {
                ge_clks[idx] = of_clk_get(gpGeDeviceNode, idx);
                if (IS_ERR(ge_clks[idx]))
                {
                    CamOsPrintf("\033[1;31m%s %d, Fail to get [Ge] %s\n\033[m", __FUNCTION__, 761, CamOfClkGetParentName(gpGeDeviceNode, idx));
                    CamOsMemRelease(ge_clks);
                    return FALSE;
                }

                CamClkDisableUnprepare(ge_clks[idx]);
                clk_put(ge_clks[idx]);
            }
            CamOsMemRelease(ge_clks);
            bRet = TRUE;
        }
    }

    return bRet;
}

MS_BOOL OSAL_GE_GetMapBase(MS_U32 *VAddr, MS_PHY *puSize)
{
    *VAddr = 0xFD000000;
    *puSize = 0x00400000;

    return TRUE;
}

MS_BOOL OSAL_GE_GetMapBase2(MS_U32 *VAddr, MS_PHY *puSize)
{
    *VAddr = 0xFD000000;
    *puSize = 0x00400000;

    return TRUE;
}

MS_U32 UtopiaInstanceGetPrivate(void *pInstance, void **ppPrivate)
{
    *ppPrivate = ((UTOPIA_INSTANCE *)pInstance)->pPrivate;

    return 0;
}

MS_U32 UtopiaInstanceCreate(MS_U32 u32PrivateSize, void **ppInstance)
{
    return 0;
}

MS_U32 UtopiaInstanceDelete(void *pInstance)
{
    return 0;
}

MS_U32 UtopiaResourceCreate(char *resourceName, MS_U32 u32PrivateSize, void **ppResource)
{
    return 0;
}

MS_U32 UtopiaModuleAddResourceEnd(void *pModuleTmp, MS_U32 u32RPoolID)
{
    return 0;
}

MS_U32 UtopiaResourceRegister(void *pModuleTmp, void *pResourceTmp, MS_U32 u32RPoolID)
{
    return 0;
}

MS_U32 UtopiaModuleAddResourceStart(void *psModuleTmp, MS_U32 u32PoolID)
{
    return 0;
}

MS_U32 UtopiaModuleSetSTRPrivate(void *pModule, MS_U32 u32STRPrivateSize)
{
    return 0;
}

MS_U32 UtopiaModuleSetupSTRFunctionPtr(void *pModuleTmp, FUtopiaSTR fpSTR)
{
    return 0;
}

MS_U32 UtopiaModuleSetupFunctionPtr(void *pModuleTmp, FUtopiaOpen fpOpen, FUtopiaClose fpClose, FUtopiaIOctl fpIoctl)
{
    return 0;
}

MS_U32 UtopiaModuleRegister(void *pModuleTmp)
{
    return 0;
}

MS_U32 UtopiaModuleCreate(MS_U32 u32ModuleID, MS_U32 u32PrivateSize, void **ppModule)
{
    return 0;
}

MS_U32 UtopiaInstanceGetModule(void *pInstance, void **ppModule)
{
    return 0;
}

MS_U32 UtopiaOpen(MS_U32 u32ModuleID, void **ppInstanceTmp, MS_U32 u32ModuleVersion, const void *const pAttribute)
{
    memset(&stgGeInstPriv, 0, sizeof(GFX_INSTANT_PRIVATE));

    stgGeInstance.u32AppRequireModuleVersion = u32ModuleVersion;
    stgGeInstance.u32ModuleVersion = u32ModuleID;
    stgGeInstance.pPrivate = &stgGeInstPriv;

    *ppInstanceTmp = &stgGeInstance;

    return 0;
}
