#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_common_param.h"
#include "mi_sys_modparam.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "mi_sys_impl.h"
#include "mi_sys_pass.h"
#include "mi_sys_proc.h"
#include "mi_sys_init.h"
#include "drv_miu.h"
#include "mi_sys_pm.h"
#include "mi_sys_local.h"
#include "sys_macros.h"

extern struct CamOsListHead_t g_miSysUserGetbufInfoList;
extern MI_BOOL g_bStrSuspendPreparing;
extern CamOsMutex_t gp_miSysUserGetbufInfoListMute;

struct CamOsListHead_t g_miSysSuspendedList;
struct CamOsListHead_t g_miSysAsyncNotAllowFreezeList;
struct CamOsListHead_t g_miSysMainNotAllowFreezeList;
MI_BOOL g_bSysSuspended;
MI_BOOL g_bSysFreezeDevPass;
CamOsMutex_t gp_miSysPmFreezeMutex;
CamOsCondition_t gp_pstFreezeWaitqueue;

void MI_SYS_PM_Init(void)
{
    CAM_OS_INIT_LIST_HEAD(&g_miSysSuspendedList);
    CAM_OS_INIT_LIST_HEAD(&g_miSysAsyncNotAllowFreezeList);
    CAM_OS_INIT_LIST_HEAD(&g_miSysMainNotAllowFreezeList);
    CamOsMutexInit(&gp_miSysPmFreezeMutex);
    CamOsConditionInit(&gp_pstFreezeWaitqueue);
}

void MI_SYS_PM_Exit(void)
{
    CamOsMutexDestroy(&gp_miSysPmFreezeMutex);
    CamOsConditionDeinit(&gp_pstFreezeWaitqueue);
}

MI_S32 MI_SYS_PM_NotAllowToFreeze(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_BOOL bMainWorkerThread);

static MI_S32 _MI_SYS_PM_PreSuspendDevPass(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    if (pstDevPass->bPmSuspendNotified == FALSE)
    {
        if (pstDevPass->stPassOpsInfo.OnPmSuspendNotify
            && pstDevPass->stPassOpsInfo.OnPmSuspendNotify(pstDevPass->pstModDev, pstDevPass->u8PassId, pstDevPass->pstModDev->pUsrData) != MI_SUCCESS)
        {
            DBG_ERR(75, "prepare suspend mod:%d dev:%d pass:%d failed\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
                    pstDevPass->u8PassId);
            return MI_ERR_SYS_FAILED;
        }
        DBG_INFO(81, "prepare suspend mod:%d dev:%d pass:%d success\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
                 pstDevPass->u8PassId);
        pstDevPass->bPmSuspendNotified = TRUE;
        if (pstDevPass->pstAsyncOutputThreadHandle)
        {
            MI_SYS_PM_NotAllowToFreeze(pstDevPass, FALSE);
        }
        if (pstDevPass->pstMainWorkerThreadHandle)
        {
            MI_SYS_PM_NotAllowToFreeze(pstDevPass, TRUE);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_PM_PostSuspendDevPass(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_SYS_BUG_ON(101, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    if (pstDevPass->bPmSuspendNotified == TRUE)
    {
        MI_U64 u64TimeStampInNs = _mi_sys_GetBootTimeInNs();

        if (pstDevPass->stPassOpsInfo.OnPmResumeNotify
            && pstDevPass->stPassOpsInfo.OnPmResumeNotify(pstDevPass->pstModDev, pstDevPass->u8PassId, pstDevPass->pstModDev->pUsrData) != MI_SUCCESS)
        {
            DBG_ERR(112, "post suspend mod:%d dev:%d pass:%d failed\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
                    pstDevPass->u8PassId);
            return MI_ERR_SYS_FAILED;
        }
        DBG_INFO(118, "post suspend mod:%d dev:%d pass:%d success\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
                 pstDevPass->u8PassId);
        pstDevPass->bPmSuspendNotified = FALSE;
        MI_PRINT(4, 4, "\0017", "\x1b[1;32m", 123, "post suspend MOD%d, DEV%d, PASS%d cost time:%lldus\n", pstDevPass->pstModDev->eModuleId,
                 pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId, (_mi_sys_GetBootTimeInNs() - u64TimeStampInNs) / 1000);
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_PM_AllowToFreeze(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_BOOL bMainWorkerThread)
{
    if (!pstDevPass->pstAsyncOutputThreadHandle && !pstDevPass->pstMainWorkerThreadHandle)
    {
        return MI_ERR_SYS_FAILED;
    }

    CamOsMutexLock(&gp_miSysPmFreezeMutex);
    if (!bMainWorkerThread)
    {
        if (CAM_OS_LIST_EMPTY(&pstDevPass->stListAsyncOutputNotAllowFreeze))
        {
            CamOsMutexUnlock(&gp_miSysPmFreezeMutex);
            return MI_ERR_SYS_NOITEM;
        }
        CAM_OS_LIST_DEL_INIT(&pstDevPass->stListAsyncOutputNotAllowFreeze);
    }
    else
    {
        if (CAM_OS_LIST_EMPTY(&pstDevPass->stListMainWorkerNotAllowFreeze))
        {
            CamOsMutexUnlock(&gp_miSysPmFreezeMutex);
            return MI_ERR_SYS_NOITEM;
        }
        CAM_OS_LIST_DEL_INIT(&pstDevPass->stListMainWorkerNotAllowFreeze);
    }
    if (CAM_OS_LIST_EMPTY(&g_miSysAsyncNotAllowFreezeList) && CAM_OS_LIST_EMPTY(&g_miSysMainNotAllowFreezeList))
    {
        CamOsConditionWakeUpAll(&gp_pstFreezeWaitqueue);
    }
    CamOsMutexUnlock(&gp_miSysPmFreezeMutex);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_PM_NotAllowToFreeze(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_BOOL bMainWorkerThread)
{
    if (!pstDevPass->pstAsyncOutputThreadHandle && !pstDevPass->pstMainWorkerThreadHandle)
    {
        return MI_ERR_SYS_FAILED;
    }

    CamOsMutexLock(&gp_miSysPmFreezeMutex);
    if (!bMainWorkerThread)
    {
        if (!CAM_OS_LIST_EMPTY(&pstDevPass->stListAsyncOutputNotAllowFreeze))
        {
            CamOsMutexUnlock(&gp_miSysPmFreezeMutex);
            return MI_ERR_SYS_EXIST;
        }
        CAM_OS_LIST_ADD_TAIL(&pstDevPass->stListAsyncOutputNotAllowFreeze, &g_miSysAsyncNotAllowFreezeList);
    }
    else
    {
        if (!CAM_OS_LIST_EMPTY(&pstDevPass->stListMainWorkerNotAllowFreeze))
        {
            CamOsMutexUnlock(&gp_miSysPmFreezeMutex);
            return MI_ERR_SYS_EXIST;
        }
        CAM_OS_LIST_ADD_TAIL(&pstDevPass->stListMainWorkerNotAllowFreeze, &g_miSysMainNotAllowFreezeList);
    }
    CamOsMutexUnlock(&gp_miSysPmFreezeMutex);
    return MI_SUCCESS;
}

static void _MI_SYS_PM_ShowAllNotFreezePass(void)
{
    MI_SYS_IMPL_DevPass_t *pstDevPass;

    DBG_WRN(224, "================= threads failed to freeze =================\n");
    CamOsMutexLock(&gp_miSysPmFreezeMutex);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstDevPass, &g_miSysAsyncNotAllowFreezeList, stListAsyncOutputNotAllowFreeze)
    {
        DBG_WRN(228, "Mod %d Dev %d Pass %d (Async thread) is not allowed to freeze\n", pstDevPass->pstModDev->eModuleId,
                pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstDevPass, &g_miSysMainNotAllowFreezeList, stListMainWorkerNotAllowFreeze)
    {
        DBG_WRN(234, "Mod %d Dev %d Pass %d (Main thread) is not allowed to freeze\n", pstDevPass->pstModDev->eModuleId,
                pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
    }
    CamOsMutexUnlock(&gp_miSysPmFreezeMutex);
}

MI_BOOL MI_SYS_PM_StrTryToFreeze(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    if (g_bSysFreezeDevPass != TRUE)
    {
        return FALSE;
    }

    DBG_INFO(254, "MOD%d, DEV%d, PASS%d normal str check all task done\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
    if (CAM_OS_LIST_EMPTY(&pstDevPass->stInputWorkingTasklist) && CAM_OS_LIST_EMPTY(&pstDevPass->stOutputWorkingTasklist)
        && CAM_OS_LIST_EMPTY(&pstDevPass->stDirectInputQueue) && CAM_OS_LIST_EMPTY(&pstDevPass->stCurWorkingInputQueue))
    {
        MI_SYS_PM_AllowToFreeze(pstDevPass, pstRTInfo->bMainWorkerThread);
        if (g_stMiSysModRefDbgParam.bEnableStrDebug)
        {
            _MI_SYS_PM_ShowAllNotFreezePass();
        }
        if (!CAM_OS_LIST_EMPTY(&g_miSysAsyncNotAllowFreezeList) || !CAM_OS_LIST_EMPTY(&g_miSysMainNotAllowFreezeList))
        {
            CamOsConditionTimedWait(&gp_pstFreezeWaitqueue,
                                    (CAM_OS_LIST_EMPTY(&g_miSysAsyncNotAllowFreezeList) && CAM_OS_LIST_EMPTY(&g_miSysMainNotAllowFreezeList))
                                        || pstDevPass->bNewEvent,
                                    500);
            return TRUE;
        }
        if (MI_SYS_TryToFreeze() == MI_SUCCESS)
        {
            CamOsThreadSchedule(TRUE, 10);
            return TRUE;
        }
        pstDevPass->s64lastAsyncWakeupEventNs = _mi_sys_GetBootTimeInNs();
        return FALSE;
    }

    MI_SYS_PM_NotAllowToFreeze(pstDevPass, pstRTInfo->bMainWorkerThread);
    if ((MI_U64)(_mi_sys_GetBootTimeInNs() - pstDevPass->s64lastAsyncWakeupEventNs) >= 1000000000 && !pstDevPass->pstLastCmdQ
        && pstDevPass->stPassOpsInfo.OnResetDevPass && !(pstDevPass->u16PmFlags & 4))
    {
        pstDevPass->stPassOpsInfo.OnResetDevPass(pstDevPass->pstModDev, _MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf),
                                                 pstDevPass->pstModDev->pUsrData);
        CamOsTsemDown(&pstDevPass->pstPmStatusSemlock);
        pstDevPass->u16PmFlags |= 4;
        CamOsTsemUp(&pstDevPass->pstPmStatusSemlock);
    }
    return FALSE;
}

static MI_S32 _MI_SYS_PM_StrPostSuspendDevPass(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_SYS_BUG_ON(324, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    DBG_INFO(326, "MOD%d, DEV%d, PASS%d str post suspend\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
    return _MI_SYS_PM_PostSuspendDevPass(pstDevPass);
}

static MI_S32 _MI_SYS_PM_StrPreSuspendDevPass(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_U64 u64TimeStampInNs = _mi_sys_GetBootTimeInNs();

    MI_SYS_BUG_ON(335, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    DBG_INFO(337, "MOD%d, DEV%d, PASS%d str prepare suspend\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
    if (_MI_SYS_PM_PreSuspendDevPass(pstDevPass) != MI_SUCCESS)
    {
        return MI_ERR_SYS_FAILED;
    }
    CamOsTsemDown(&pstDevPass->pstPmStatusSemlock);
    pstDevPass->u16PmFlags |= 2;
    CamOsTsemUp(&pstDevPass->pstPmStatusSemlock);
    CamOsConditionWakeUpAll(&pstDevPass->pstInputThreadWaitqueue);
    CamOsConditionWakeUpAll(&pstDevPass->pstOutputThreadWaitqueue);
    CamOsPrintf("\0017presuspend mod:%d dev:%d pass:%d cost time:%lldus\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
                pstDevPass->u8PassId, (_mi_sys_GetBootTimeInNs() - u64TimeStampInNs) / 1000);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_PM_StrSuspendDevPass(void)
{
    MI_U8 u8PassId;
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_SYS_IMPL_DevPass_t *pstDevPassTmp;
    struct CamOsListHead_t listOfLaterSuspendDevpass;
    struct CamOsListHead_t *pos;
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_BUF_Ref_t *pstBufTmp;
    MI_U64 u64TimeStampInNs = _mi_sys_GetBootTimeInNs();

    CAM_OS_INIT_LIST_HEAD(&listOfLaterSuspendDevpass);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_ModDev_t, stListModDev);
        MI_SYS_BUG_ON(373, !pstModDev);
        for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
        {
            pstDevPass = &pstModDev->pstDevPasses[u8PassId];
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstDevPass->stCurWorkingInputQueue, stListInPass)
            {
                CAM_OS_LIST_DEL(&pstBufRef->stListInPort);
                CAM_OS_LIST_DEL(&pstBufRef->stListInPass);
                MI_SYS_BUF_ReleaseBufref(pstBufRef);
            }
            if (pstDevPass->stPassOpsInfo.OnSuspend)
            {
                MI_U64 u64SuspendStartTimeInNs = _mi_sys_GetBootTimeInNs();

                if (pstDevPass->u8InputPortNum == 0 && pstDevPass->u8OutputPortNum == 0)
                {
                    CAM_OS_LIST_ADD_TAIL(&pstDevPass->stListInSuspended, &listOfLaterSuspendDevpass);
                    continue;
                }
                if (pstDevPass->stPassOpsInfo.OnSuspend(pstDevPass->pstModDev, u8PassId, _MI_SYS_CMDQ_GetPhaseMhalcmdq(pstDevPass->pstLastCmdQ),
                                                        E_MI_SYS_NORMAL_STR, pstDevPass->pstModDev->pUsrData)
                    != MI_SUCCESS)
                {
                    DBG_ERR(405, "MOD%d, DEV%d, PASS%d suspend failed\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
                            pstDevPass->u8PassId);
                    return MI_ERR_SYS_FAILED;
                }
                CamOsPrintf("\0017suspend mod:%d dev:%d pass:%d cost time:%lldus\n", pstDevPass->pstModDev->eModuleId,
                            pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId,
                            (_mi_sys_GetBootTimeInNs() - u64SuspendStartTimeInNs) / 1000);
                CAM_OS_LIST_ADD_TAIL(&pstDevPass->stListInSuspended, &g_miSysSuspendedList);
                pstDevPass->ePmStatus = E_MI_SYS_SUSPEND;
                DBG_INFO(417, "MOD%d, DEV%d, PASS%d suspend finished\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
                         pstDevPass->u8PassId);
            }
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevPass, pstDevPassTmp, &listOfLaterSuspendDevpass, stListInSuspended)
    {
        if (pstDevPass->stPassOpsInfo.OnSuspend(pstDevPass->pstModDev, pstDevPass->u8PassId, _MI_SYS_CMDQ_GetPhaseMhalcmdq(pstDevPass->pstLastCmdQ),
                                                E_MI_SYS_NORMAL_STR, pstDevPass->pstModDev->pUsrData)
            != MI_SUCCESS)
        {
            DBG_ERR(430, "MOD%d, DEV%d, PASS%d suspend failed\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
                    pstDevPass->u8PassId);
            return MI_ERR_SYS_FAILED;
        }
        CAM_OS_LIST_DEL_INIT(&pstDevPass->stListInSuspended);
        CAM_OS_LIST_ADD_TAIL(&pstDevPass->stListInSuspended, &g_miSysSuspendedList);
        pstDevPass->ePmStatus = E_MI_SYS_SUSPEND;
        DBG_INFO(439, "MOD%d, DEV%d, PASS%d suspend finished\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
                 pstDevPass->u8PassId);
    }
    CamOsPrintf("\0017suspend devpass cost time:%lldus\n", (_mi_sys_GetBootTimeInNs() - u64TimeStampInNs) / 1000);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_PM_StrResumeDevPass(void)
{
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_SYS_IMPL_DevPass_t *pstDevPassTmp;

    g_miSysInternalApis.mi_sys_RecodeTimeStamp(452, "resume_devpass_start+");
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevPass, pstDevPassTmp, &g_miSysSuspendedList, stListInSuspended)
    {
        MI_U64 u64TimeStampInNs = _mi_sys_GetBootTimeInNs();

        CAM_OS_LIST_DEL_INIT(&pstDevPass->stListInSuspended);
        if (pstDevPass->stPassOpsInfo.OnResume)
        {
            if (pstDevPass->stPassOpsInfo.OnResume(pstDevPass->pstModDev, pstDevPass->u8PassId, _MI_SYS_CMDQ_GetPhaseMhalcmdq(pstDevPass->pstLastCmdQ),
                                                   E_MI_SYS_NORMAL_STR, pstDevPass->pstModDev->pUsrData)
                != MI_SUCCESS)
            {
                DBG_ERR(466, "MOD%d, DEV%d, PASS%d resume failed\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
                        pstDevPass->u8PassId);
                continue;
            }
            pstDevPass->ePmStatus = E_MI_SYS_ACTIVE;
            DBG_INFO(472, "MOD%d, DEV%d, PASS%d resume finished\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
                     pstDevPass->u8PassId);
        }
        CamOsPrintf("\0017resume MOD%d, DEV%d, PASS%d cost time:%lldus\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
                    pstDevPass->u8PassId, (_mi_sys_GetBootTimeInNs() - u64TimeStampInNs) / 1000);
    }
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(481, "resume_devpass_end+");
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_PM_StrResumeHwMmu(void)
{
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(488, "resume_miu_hwmmu_start+");
    if (drv_miu_init() != 0)
    {
        DBG_ERR(492, "drv_miu_init FAIL \n");
        return MI_ERR_SYS_FAILED;
    }
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(496, "resume_miu_hwmmu_end+");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_PM_StrSuspend(void)
{
    DBG_ENTER(503, "mi sys suspend enter\n");
    g_bSysFreezeDevPass = FALSE;
    if (_MI_SYS_PM_StrSuspendDevPass() != MI_SUCCESS)
    {
        DBG_ERR(508, "suspend devpass failed\n");
        goto resume_devpass;
    }
    return MI_SUCCESS;

resume_devpass:
    _MI_SYS_PM_StrResumeDevPass();
    return MI_ERR_SYS_FAILED;
}

MI_S32 MI_SYS_PM_StrSuspendLate(void)
{
    MI_U64 u64TimeStampInNs = _mi_sys_GetBootTimeInNs();

    DBG_ENTER(523, "mi sys suspend late enter\n");
    if (MI_SYS_CMDQ_Suspend() != MI_SUCCESS)
    {
        DBG_ERR(527, "suspend cmdq failed\n");
        return MI_ERR_SYS_FAILED;
    }
    g_bSysSuspended = TRUE;
    CamOsPrintf("\0017late suspend devpass cost time:%lldus\n", (_mi_sys_GetBootTimeInNs() - u64TimeStampInNs) / 1000);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_PM_StrResumeEarly(void)
{
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(541, "mi_early_resume_start+");
    DBG_ENTER(543, "mi sys resume early\n");
    if (g_bSysSuspended)
    {
        if (_MI_SYS_PM_StrResumeHwMmu() != MI_SUCCESS)
        {
            DBG_ERR(548, "resume hw mmu failed\n");
            return MI_ERR_SYS_FAILED;
        }
        if (MI_SYS_MPROTECT_ResumeMiuProtect() != 0)
        {
            DBG_ERR(554, "resume miu protect failed\n");
            return MI_ERR_SYS_FAILED;
        }
        if (MI_SYS_CMDQ_Resume() != MI_SUCCESS)
        {
            DBG_ERR(560, "resume cmdq failed\n");
            return MI_ERR_SYS_FAILED;
        }
        g_bSysSuspended = FALSE;
    }
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(567, "mi_early_resume_end+");
    return MI_SUCCESS;
}

static void _MI_SYS_PM_ResumeClear(void)
{
    MI_SYS_IMPL_ModDev_t *pstModDev;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstModDev, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList, stListModDev)
    {
        MI_U8 u8PassId;

        for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
        {
            MI_U32 u32ChnId;
            MI_SYS_IMPL_DevPass_t *pstDevPass = &pstModDev->pstDevPasses[u8PassId];

            for (u32ChnId = 0; u32ChnId < pstModDev->u16DevChnNum; u32ChnId++)
            {
                MI_SYS_IMPL_ChnPass_t *pstChnPass = &pstModDev->astDevChn[u32ChnId].pastChnPass[pstDevPass->u8PassId];
                int i;

                MI_SYS_IMPL_ResetChn(pstChnPass);
                for (i = 0; i < pstChnPass->u8OutputPortNum; i++)
                {
                    MI_SYS_IMPL_OutputPort_t *pstOutputPort = &pstChnPass->pstOutputPorts[i];

                    MI_SYS_FRC_ResetOutputPort(pstOutputPort);
                    if (pstOutputPort->pstUserPort)
                    {
                        MI_SYS_FRC_ResetInputPort(pstOutputPort->pstUserPort);
                    }
                }
                for (i = 0; i < pstChnPass->u8InputPortNum; i++)
                {
                    MI_SYS_FRC_ResetInputPort(&pstChnPass->pstInputPorts[i]);
                }
            }
        }
    }
}

MI_S32 MI_SYS_PM_StrResume(void)
{
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(615, "mi_resume_start+");
    DBG_ENTER(617, "mi sys resume enter\n");
    _MI_SYS_PM_StrResumeDevPass();
    _MI_SYS_PM_ResumeClear();
    g_bStrSuspendPreparing = FALSE;
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(628, "mi_resume_end+");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_PM_StrUserPitureSuspendPrepare(void)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData;

    CamOsMutexLock(&gp_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstHandleData, &g_miSysUserGetbufInfoList, stList)
    {
        if (pstHandleData->pstUserPictureWorkThreadInfo)
        {
            DBG_INFO(642, "wake up UserPictureWorkerThread\n");
            CamOsAtomicSet(&pstHandleData->pstUserPictureWorkThreadInfo->stAtomWakeUp, 1);
            CamOsConditionWakeUpAll(&pstHandleData->pstUserPictureWorkThreadInfo->pstUserPictureThreadWaitqueue);
        }
    }
    CamOsMutexUnlock(&gp_miSysUserGetbufInfoListMute);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_PM_StrSuspendPrepare(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8PassId;
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    struct CamOsListHead_t listOfSuspendPreparedDevpass;
    struct CamOsListHead_t *pos;
    MI_U64 u64TimeStampInNs = _mi_sys_GetBootTimeInNs();

    g_bStrSuspendPreparing = TRUE;
    CAM_OS_INIT_LIST_HEAD(&listOfSuspendPreparedDevpass);
    MI_SYS_PM_StrUserPitureSuspendPrepare();
    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_ModDev_t, stListModDev);
        MI_SYS_BUG_ON(675, !pstModDev);
        for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
        {
            pstDevPass = &pstModDev->pstDevPasses[u8PassId];
            s32Ret = _MI_SYS_PM_StrPreSuspendDevPass(pstDevPass);
            if (s32Ret != MI_SUCCESS)
            {
                goto prepare_end;
            }
            CAM_OS_LIST_ADD(&pstDevPass->stListInSuspended, &listOfSuspendPreparedDevpass);
        }
    }

prepare_end:
    CamOsPrintf("\0017pre suspend devpass cost time:%lldus\n", (_mi_sys_GetBootTimeInNs() - u64TimeStampInNs) / 1000);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_IMPL_DevPass_t *pstDevPass;
        MI_SYS_IMPL_DevPass_t *pstDevPassTmp;

        g_bStrSuspendPreparing = FALSE;
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevPass, pstDevPassTmp, &listOfSuspendPreparedDevpass, stListInSuspended)
        {
            _MI_SYS_PM_StrPostSuspendDevPass(pstDevPass);
            CAM_OS_LIST_DEL_INIT(&pstDevPass->stListInSuspended);
        }
    }
    else
    {
        g_bSysFreezeDevPass = TRUE;
        CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList)
        {
            pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_ModDev_t, stListModDev);
            MI_SYS_BUG_ON(716, !pstModDev);
            for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
            {
                pstDevPass = &pstModDev->pstDevPasses[u8PassId];
                CamOsTsemDown(&pstDevPass->pstPmStatusSemlock);
                pstDevPass->u16PmFlags |= 2;
                CamOsTsemUp(&pstDevPass->pstPmStatusSemlock);
                CamOsConditionWakeUpAll(&pstDevPass->pstInputThreadWaitqueue);
                CamOsConditionWakeUpAll(&pstDevPass->pstOutputThreadWaitqueue);
            }
        }
    }
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    return s32Ret;
}

MI_S32 MI_SYS_PM_StrPostSuspend(void)
{
    MI_U8 u8PassId;
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    struct CamOsListHead_t *pos;

    g_miSysInternalApis.mi_sys_RecodeTimeStamp(741, "mi_post_suspend_start+");
    g_bStrSuspendPreparing = FALSE;
    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_ModDev_t, stListModDev);
        MI_SYS_BUG_ON(749, !pstModDev);
        for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
        {
            pstDevPass = &pstModDev->pstDevPasses[u8PassId];
            _MI_SYS_PM_StrPostSuspendDevPass(pstDevPass);
        }
    }
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(759, "mi_post_suspend_end+");
    return MI_SUCCESS;
}
