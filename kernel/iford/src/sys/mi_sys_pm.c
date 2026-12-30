#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_common_param.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_cmdq.h"
#include "sys/mi_sys_impl.h"
#include "mi_sys_proc.h"
#include "drv_miu.h"
#include "mi_sys_pm.h"
#include "mi_sys_local.h"

struct CamOsListHead_t g_miSysSuspendedList = {NULL, NULL};
static MI_BOOL         g_bSysSuspended;
CamOsMutex_t           g_miSysPmNotifyMutex;

static MI_S32 _MI_SYS_PM_PreSuspendDevPass(MI_SYS_DevPass_t *pstDevPass)
{
    if (pstDevPass->bPmSuspendNotified == FALSE)
    {
        if (pstDevPass->stPassOpsInfo.OnPmSuspendNotify
            && pstDevPass->stPassOpsInfo.OnPmSuspendNotify(pstDevPass->pstModDev, pstDevPass->u8PassId,
                                                           pstDevPass->pstModDev->pUsrData)
                   != MI_SUCCESS)
        {
            DBG_ERR(53, "prepare suspend mod:%d dev:%d pass:%d failed\n", pstDevPass->pstModDev->eModuleId,
                    pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
            return MI_ERR_SYS_FAILED;
        }
        DBG_INFO(62, "prepare suspend mod:%d dev:%d pass:%d success\n", pstDevPass->pstModDev->eModuleId,
                 pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
        pstDevPass->bPmSuspendNotified = TRUE;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_PM_PostSuspendDevPass(MI_SYS_DevPass_t *pstDevPass)
{
    MI_SYS_BUG_ON(76, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    if (pstDevPass->bPmSuspendNotified == TRUE)
    {
        MI_U64 u64TimeStampInNs = mi_sys_get_boot_time_in_ns();

        if (pstDevPass->stPassOpsInfo.OnPmResumeNotify
            && pstDevPass->stPassOpsInfo.OnPmResumeNotify(pstDevPass->pstModDev, pstDevPass->u8PassId,
                                                          pstDevPass->pstModDev->pUsrData)
                   != MI_SUCCESS)
        {
            DBG_ERR(86, "post suspend mod:%d dev:%d pass:%d failed\n", pstDevPass->pstModDev->eModuleId,
                    pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
            return MI_ERR_SYS_FAILED;
        }
        DBG_INFO(95, "post suspend mod:%d dev:%d pass:%d success\n", pstDevPass->pstModDev->eModuleId,
                 pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
        pstDevPass->bPmSuspendNotified = FALSE;
        MI_PRINT(4, 4, "\0017", "\x1b[1;32m", 103, "post suspend MOD%d, DEV%d, PASS%d cost time:%lldus\n",
                 pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId,
                 (mi_sys_get_boot_time_in_ns() - u64TimeStampInNs) / 1000);
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_PM_PostSuspendDevPass(MI_SYS_DevPass_t *pstDevPass, mi_sys_TaskStatus_e eTaskStatus)
{
    if (eTaskStatus == E_MI_SYS_TASK_RUNING)
    {
        return _MI_SYS_PM_PostSuspendDevPass(pstDevPass);
    }
    return MI_SUCCESS;
}

MI_BOOL MI_SYS_PM_StrCheck(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    if (!(pstDevPass->u16PmFlags & 1))
    {
        return FALSE;
    }

    DBG_INFO(140, "MOD%d, DEV%d, PASS%d normal str check all task done\n", pstDevPass->pstModDev->eModuleId,
             pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
    if (CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist)
        && CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist))
    {
        if (MI_SYS_TryToFreeze() == MI_SUCCESS)
        {
            DBG_INFO(150, "try_to_freeze fail, retry again!!!\n");
            CamOsThreadSchedule(TRUE, 10);
            return TRUE;
        }
        if (pstDevPass->main_worker_thread_handle && !pstDevPass->u8InputPortNum)
        {
            return TRUE;
        }
        pstDevPass->last_async_wakeup_event_NS = mi_sys_get_boot_time_in_ns();
        return FALSE;
    }

    if ((MI_U64)(mi_sys_get_boot_time_in_ns() - pstDevPass->last_async_wakeup_event_NS) >= 1000000000
        && !pstDevPass->pstLastCmdQ && pstDevPass->stPassOpsInfo.OnResetDevPass && !(pstDevPass->u16PmFlags & 4))
    {
        pstDevPass->stPassOpsInfo.OnResetDevPass(pstDevPass->pstModDev,
                                                 _MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf),
                                                 pstDevPass->pstModDev->pUsrData);
        CamOsTsemDown(&pstDevPass->PmStatusSemlock);
        pstDevPass->u16PmFlags |= 4;
        CamOsTsemUp(&pstDevPass->PmStatusSemlock);
    }
    return FALSE;
}

static MI_S32 _MI_SYS_PM_StrPostSuspendDevPass(MI_SYS_DevPass_t *pstDevPass)
{
    MI_SYS_BUG_ON(187, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    DBG_INFO(189, "MOD%d, DEV%d, PASS%d str post suspend\n", pstDevPass->pstModDev->eModuleId,
             pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
    if (!pstDevPass->u8InputPortNum && !pstDevPass->u8OutputPortNum)
    {
        _MI_SYS_PM_PostSuspendDevPass(pstDevPass);
    }
    CamOsTsemDown(&pstDevPass->PmStatusSemlock);
    pstDevPass->u16PmFlags &= ~3;
    pstDevPass->u16PmFlags |= 2;
    CamOsTsemUp(&pstDevPass->PmStatusSemlock);
    CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
    CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
    if (pstDevPass->main_worker_thread_handle)
    {
        CamOsThreadWakeUp(pstDevPass->main_worker_thread_handle);
    }
    if (pstDevPass->async_output_thread_handle)
    {
        CamOsThreadWakeUp(pstDevPass->async_output_thread_handle);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_PM_StrInferPostSuspendDevPass(MI_SYS_DevPass_t *pstDevPass)
{
    MI_U32              u32ChnId;
    MI_SYS_ModDev_t *   pstModDev = pstDevPass->pstModDev;
    MI_SYS_PmSyncInfo_t stPmSyncInfo;

    CamOsMemset(&stPmSyncInfo, 0, sizeof(stPmSyncInfo));
    stPmSyncInfo.ePmMode                    = E_MI_SYS_NORMAL_STR;
    stPmSyncInfo.ePmSyncStatus              = E_MI_SYS_PM_SYNC_POSTSUSPEND;
    stPmSyncInfo.pstPmRootDevPass           = pstDevPass;
    stPmSyncInfo.stPmSyncOps.InferGraphFunc = _MI_SYS_PM_StrPostSuspendDevPass;

    for (u32ChnId = 0; u32ChnId < pstModDev->u16DevChnNum; u32ChnId++)
    {
        MI_SYS_DevChn_t * pstDevChn = &pstModDev->astDevChn[u32ChnId];
        MI_SYS_ChnPass_t *pstChnPass;

        MI_SYS_BUG_ON(233, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
        pstChnPass = &pstDevChn->astChnPass[pstDevPass->u8PassId];
        MI_SYS_BUG_ON(235, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        MI_SYS_InferGraph_PmSyncChnPassDescent(&stPmSyncInfo, pstChnPass);
    }
    if (stPmSyncInfo.ePmSyncStatus == E_MI_SYS_PM_SYNC_POSTSUSPEND)
    {
        return _MI_SYS_PM_StrPostSuspendDevPass(pstDevPass);
    }
    return MI_ERR_SYS_FAILED;
}

static MI_S32 _MI_SYS_PM_StrPreSuspendDevPass(MI_SYS_DevPass_t *pstDevPass)
{
    MI_S32 s32Ret           = MI_SUCCESS;
    MI_U64 u64TimeStampInNs = mi_sys_get_boot_time_in_ns();

    MI_SYS_BUG_ON(251, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    DBG_INFO(253, "MOD%d, DEV%d, PASS%d str prepare suspend\n", pstDevPass->pstModDev->eModuleId,
             pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
    CamOsTsemDown(&pstDevPass->PmStatusSemlock);
    pstDevPass->u16PmFlags |= 1;
    CamOsTsemUp(&pstDevPass->PmStatusSemlock);

    s32Ret = _MI_SYS_PM_PreSuspendDevPass(pstDevPass);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsTsemDown(&pstDevPass->PmStatusSemlock);
        pstDevPass->u16PmFlags &= ~1;
        CamOsTsemUp(&pstDevPass->PmStatusSemlock);
        return MI_ERR_SYS_FAILED;
    }
    CamOsTsemDown(&pstDevPass->PmStatusSemlock);
    pstDevPass->u16PmFlags |= 2;
    CamOsTsemUp(&pstDevPass->PmStatusSemlock);
    CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
    CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
    CamOsPrintf("\0017presuspend mod:%d dev:%d pass:%d cost time:%lldus\n", pstDevPass->pstModDev->eModuleId,
                pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId,
                (mi_sys_get_boot_time_in_ns() - u64TimeStampInNs) / 1000);
    return s32Ret;
}

static MI_S32 _MI_SYS_PM_StrInferPreSuspendDevPass(MI_SYS_DevPass_t *pstDevPass)
{
    MI_U32              u32ChnId;
    MI_SYS_ModDev_t *   pstModDev = pstDevPass->pstModDev;
    MI_SYS_PmSyncInfo_t stPmSyncInfo;
    struct CamOsListHead_t *pos, *posN;

    MI_SYS_BUG_ON(293, !pstModDev);
    CamOsMemset(&stPmSyncInfo, 0, sizeof(stPmSyncInfo));
    stPmSyncInfo.ePmMode                    = E_MI_SYS_NORMAL_STR;
    stPmSyncInfo.ePmSyncStatus              = E_MI_SYS_PM_SYNC_PRESUSPEND;
    stPmSyncInfo.pstPmRootDevPass           = pstDevPass;
    stPmSyncInfo.stPmSyncOps.InferGraphFunc = _MI_SYS_PM_StrPreSuspendDevPass;
    CAM_OS_INIT_LIST_HEAD(&stPmSyncInfo.list_of_pm_sync_done_devpass);

    for (u32ChnId = 0; u32ChnId < pstModDev->u16DevChnNum; u32ChnId++)
    {
        MI_SYS_DevChn_t * pstDevChn = &pstModDev->astDevChn[u32ChnId];
        MI_SYS_ChnPass_t *pstChnPass;

        MI_SYS_BUG_ON(304, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
        pstChnPass = &pstDevChn->astChnPass[pstDevPass->u8PassId];
        MI_SYS_BUG_ON(306, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        MI_SYS_InferGraph_PmSyncChnPassDescent(&stPmSyncInfo, pstChnPass);
    }
    if (stPmSyncInfo.ePmSyncStatus == E_MI_SYS_PM_SYNC_PRESUSPEND
        && _MI_SYS_PM_StrPreSuspendDevPass(pstDevPass) == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    CAM_OS_LIST_FOR_EACH_SAFE(pos, posN, &stPmSyncInfo.list_of_pm_sync_done_devpass)
    {
        _MI_SYS_PM_StrPostSuspendDevPass(CAM_OS_CONTAINER_OF(pos, MI_SYS_DevPass_t, list_in_pm_sync));
    }
    return MI_ERR_SYS_FAILED;
}

static MI_S32 _MI_SYS_PM_StrSuspendDevPass(void)
{
    MI_U8                   u8PassId;
    MI_SYS_ModDev_t *       pstModDev;
    MI_SYS_DevPass_t *      pstDevPass;
    MI_SYS_DevPass_t *      pstDevPassTmp;
    struct CamOsListHead_t  list_of_later_suspend_devpass;
    struct CamOsListHead_t *pos;
    MI_U64                  u64TimeStampInNs = mi_sys_get_boot_time_in_ns();

    CAM_OS_INIT_LIST_HEAD(&list_of_later_suspend_devpass);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(343, !pstModDev);
        for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
        {
            pstDevPass = &pstModDev->pstDevPasses[u8PassId];
            if (pstDevPass->ePmStatus == E_MI_SYS_SUSPEND && MI_SYS_PM_RuntimeIsPrivPd(pstDevPass->u32PDId))
            {
                continue;
            }
            if (pstDevPass->stPassOpsInfo.OnSuspend)
            {
                MI_U64 u64SuspendStartTimeInNs = mi_sys_get_boot_time_in_ns();

                if (!pstDevPass->u8InputPortNum && !pstDevPass->u8OutputPortNum)
                {
                    CAM_OS_LIST_ADD_TAIL(&pstDevPass->list_in_suspended, &list_of_later_suspend_devpass);
                    continue;
                }
                if (pstDevPass->stPassOpsInfo.OnSuspend(pstDevPass->pstModDev, u8PassId,
                                                        _MI_SYS_Cmdq_GetPhaseMhalcmdq(pstDevPass->pstLastCmdQ),
                                                        E_MI_SYS_NORMAL_STR, pstDevPass->pstModDev->pUsrData)
                    != MI_SUCCESS)
                {
                    DBG_ERR(368, "MOD%d, DEV%d, PASS%d suspend failed\n", pstDevPass->pstModDev->eModuleId,
                            pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
                    return MI_ERR_SYS_FAILED;
                }
                CamOsPrintf("\0017suspend mod:%d dev:%d pass:%d cost time:%lldus\n",
                            pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId,
                            (mi_sys_get_boot_time_in_ns() - u64SuspendStartTimeInNs) / 1000);
                CAM_OS_LIST_ADD_TAIL(&pstDevPass->list_in_suspended, &g_miSysSuspendedList);
                pstDevPass->ePmStatus = E_MI_SYS_SUSPEND;
                DBG_INFO(384, "MOD%d, DEV%d, PASS%d suspend finished\n", pstDevPass->pstModDev->eModuleId,
                         pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
            }
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevPass, pstDevPassTmp, &list_of_later_suspend_devpass, list_in_suspended)
    {
        if (pstDevPass->stPassOpsInfo.OnSuspend(pstDevPass->pstModDev, pstDevPass->u8PassId,
                                                _MI_SYS_Cmdq_GetPhaseMhalcmdq(pstDevPass->pstLastCmdQ),
                                                E_MI_SYS_NORMAL_STR, pstDevPass->pstModDev->pUsrData)
            != MI_SUCCESS)
        {
            DBG_ERR(399, "MOD%d, DEV%d, PASS%d suspend failed\n", pstDevPass->pstModDev->eModuleId,
                    pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
            return MI_ERR_SYS_FAILED;
        }
        CAM_OS_LIST_DEL_INIT(&pstDevPass->list_in_suspended);
        CAM_OS_LIST_ADD_TAIL(&pstDevPass->list_in_suspended, &g_miSysSuspendedList);
        pstDevPass->ePmStatus = E_MI_SYS_SUSPEND;
        DBG_INFO(410, "MOD%d, DEV%d, PASS%d suspend finished\n", pstDevPass->pstModDev->eModuleId,
                 pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
    }
    CamOsPrintf("\0017suspend devpass cost time:%lldus\n", (mi_sys_get_boot_time_in_ns() - u64TimeStampInNs) / 1000);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_PM_StrResumeDevPass(void)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_DevPass_t *pstDevPassTmp;

    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(426, "resume_devpass_start+");
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevPass, pstDevPassTmp, &g_miSysSuspendedList, list_in_suspended)
    {
        MI_U64 u64TimeStampInNs = mi_sys_get_boot_time_in_ns();

        CAM_OS_LIST_DEL_INIT(&pstDevPass->list_in_suspended);
        if (pstDevPass->stPassOpsInfo.OnResume)
        {
            if (pstDevPass->stPassOpsInfo.OnResume(pstDevPass->pstModDev, pstDevPass->u8PassId,
                                                   _MI_SYS_Cmdq_GetPhaseMhalcmdq(pstDevPass->pstLastCmdQ),
                                                   E_MI_SYS_NORMAL_STR, pstDevPass->pstModDev->pUsrData)
                != MI_SUCCESS)
            {
                DBG_ERR(441, "MOD%d, DEV%d, PASS%d resume failed\n", pstDevPass->pstModDev->eModuleId,
                        pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
                continue;
            }
            pstDevPass->ePmStatus = E_MI_SYS_ACTIVE;
            DBG_INFO(449, "MOD%d, DEV%d, PASS%d resume finished\n", pstDevPass->pstModDev->eModuleId,
                     pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
        }
        CamOsPrintf("\0017resume MOD%d, DEV%d, PASS%d cost time:%lldus\n", pstDevPass->pstModDev->eModuleId,
                    pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId,
                    (mi_sys_get_boot_time_in_ns() - u64TimeStampInNs) / 1000);
    }
    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(462, "resume_devpass_end+");
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_PM_StrResumeHwMmu(void)
{
    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(469, "resume_miu_hwmmu_start+");
    if (sstar_miu_init() != 0)
    {
        DBG_ERR(474, "sstar_miu_init FAIL \n");
        return MI_ERR_SYS_FAILED;
    }

    if (g_bHwSupportMmu && g_mmuMmaEnable)
    {
        MI_SYS_Mma_Allocator_t *pst_mma_allocator;
        struct CamOsListHead_t *pos, *q;
        MI_BOOL                 bEnable = FALSE;
        MI_U16                  nRegion;
        MI_U16                  nReplaceRegion;

        CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
        {
            pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
            if (pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__
                || CAM_OS_LIST_EMPTY(&pst_mma_allocator->list))
            {
                DBG_ERR(494, "pst_mma_allocator Invalid \n");
                goto exit_fail;
            }
            nReplaceRegion = (CamOsMemPhysToMiu(pst_mma_allocator->heap_base_cpu_bus_addr) >> (g_u16PageMode + 27))
                             & (0x1ff >> g_u16PageMode);
            nRegion        = (0x40000000 >> (g_u16PageMode + 27)) & (0x1ff >> g_u16PageMode);
            if (nReplaceRegion < nRegion
                && (unsigned long)((nReplaceRegion + 1) * (0x8000 << g_u16PageMode)) << 12
                       >= (unsigned long)CamOsMemPhysToMiu(pst_mma_allocator->heap_base_cpu_bus_addr)
                              + pst_mma_allocator->length)
            {
                bEnable = TRUE;
            }
            if (!CamOsStrncmp("imi_mma_heap", pst_mma_allocator->heap_name, CamOsStrlen(pst_mma_allocator->heap_name))
                || !CamOsStrncmp("mma_heap_codec", pst_mma_allocator->heap_name,
                                 CamOsStrlen(pst_mma_allocator->heap_name))
                || !CamOsStrncmp("mma_heap_ipu", pst_mma_allocator->heap_name,
                                 CamOsStrlen(pst_mma_allocator->heap_name))
                || !CamOsStrncmp("mma_heap_dsp", pst_mma_allocator->heap_name, CamOsStrlen("mma_heap_dsp")))
            {
                bEnable = FALSE;
                continue;
            }
            if (bEnable && g_mmuMmaEnable)
            {
                MI_U32 i;

                sstar_miu_mmu_reset();
                sstar_miu_mmu_set_page_size(g_u16PageMode);
                if (sstar_miu_mmu_set_region(nRegion, nReplaceRegion)
                    && sstar_miu_mmu_set_region(nReplaceRegion, nReplaceRegion))
                {
                    DBG_ERR(533, "sstar_miu_mmu_set_region error\n");
                    goto exit_fail;
                }
                sstar_mmu_callback_func(MI_SYS_Mma_MmuCallback);
                sstar_miu_mmu_enable(TRUE);
                for (i = 0; i < g_mmu_entry_real_num; i++)
                {
                    if (CamOsAtomicRead(&pst_mma_allocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt[i]))
                    {
                        MI_SYS_Mma_MmuPaSlice_t *pstMMUPASlice =
                            pst_mma_allocator->pstMmaMmuInfo->ppstmmu_va2pa_map[i];

                        if (pstMMUPASlice < &pst_mma_allocator->pstMmaMmuInfo->pstmmu_pa_slices[0]
                            || pstMMUPASlice
                                   >= &pst_mma_allocator->pstMmaMmuInfo->pstmmu_pa_slices[g_mmu_entry_real_num])
                        {
                            DBG_ERR(553, "pstMMUPASlice Invalid\n");
                            goto exit_fail;
                        }
                        sstar_miu_mmu_map_entry(i, (pstMMUPASlice->phy_addr >> (g_u16PageMode + 15)) & 0xfff);
                    }
                }
                break;
            }
        }
        CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    }
    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(568, "resume_miu_hwmmu_end+");
    return MI_SUCCESS;

exit_fail:
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    return MI_ERR_SYS_FAILED;
}

MI_S32 MI_SYS_PM_StrSuspend(void)
{
    DBG_ENTER(575, "mi sys suspend enter\n");
    if (_MI_SYS_PM_StrSuspendDevPass() != MI_SUCCESS)
    {
        DBG_ERR(579, "suspend devpass failed\n");
        goto resume_devpass;
    }
    return MI_SUCCESS;

resume_devpass:
    _MI_SYS_PM_StrResumeDevPass();
    return MI_ERR_SYS_FAILED;
}

MI_S32 MI_SYS_PM_StrSuspendLate(void)
{
    MI_U64 u64TimeStampInNs = mi_sys_get_boot_time_in_ns();

    DBG_ENTER(594, "mi sys suspend late enter\n");
    if (MI_SYS_Cmdq_Suspend() != MI_SUCCESS)
    {
        DBG_ERR(598, "suspend cmdq failed\n");
        return MI_ERR_SYS_FAILED;
    }
    g_bSysSuspended = TRUE;
    CamOsPrintf("\0017late suspend devpass cost time:%lldus\n",
                (mi_sys_get_boot_time_in_ns() - u64TimeStampInNs) / 1000);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_PM_StrResumeEarly(void)
{
    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(612, "mi_early_resume_start+");
    DBG_ENTER(614, "mi sys resume early\n");
    if (g_bSysSuspended)
    {
        if (_MI_SYS_PM_StrResumeHwMmu() != MI_SUCCESS)
        {
            DBG_ERR(619, "resume hw mmu failed\n");
            return MI_ERR_SYS_FAILED;
        }
        if (MI_SYS_Mprotect_ResumeMiuProtect() != 0)
        {
            DBG_ERR(625, "resume miu protect failed\n");
            return MI_ERR_SYS_FAILED;
        }
        if (MI_SYS_Cmdq_Resume() != MI_SUCCESS)
        {
            DBG_ERR(631, "resume cmdq failed\n");
            return MI_ERR_SYS_FAILED;
        }
        g_bSysSuspended = FALSE;
    }
    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(638, "mi_early_resume_end+");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_PM_StrResume(void)
{
    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(645, "mi_resume_start+");
    DBG_ENTER(647, "mi sys resume enter\n");
    _MI_SYS_PM_StrResumeDevPass();
    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(654, "mi_resume_end+");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_PM_StrSuspendPrepare(void)
{
    struct CamOsListHead_t *pos;
    MI_U8                   u8PassId;
    MI_SYS_ModDev_t *       pstModDev;
    MI_SYS_DevPass_t *      pstDevPass;
    MI_S32                  s32Ret = MI_SUCCESS;
    struct CamOsListHead_t  list_of_suspend_prepared_devpass;
    MI_U64                  u64TimeStampInNs = mi_sys_get_boot_time_in_ns();

    CAM_OS_INIT_LIST_HEAD(&list_of_suspend_prepared_devpass);
    CamOsMutexLock(&g_miSysPmNotifyMutex);
    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(680, !pstModDev);
        for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
        {
            pstDevPass = &pstModDev->pstDevPasses[u8PassId];
            if (!pstDevPass->stInferDAGInfo.bFinalRenderRootFlag
                && !pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive)
            {
                DBG_INFO(689, "Skip NON-SelfDrive MOD%d, DEV%d, PASS%d\n", pstDevPass->pstModDev->eModuleId,
                         pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
                continue;
            }
            if (_MI_SYS_PM_StrInferPreSuspendDevPass(pstDevPass) != MI_SUCCESS)
            {
                s32Ret = MI_ERR_SYS_FAILED;
                goto prepare_end;
            }
            CAM_OS_LIST_ADD(&pstDevPass->list_in_suspended, &list_of_suspend_prepared_devpass);
        }
    }

prepare_end:
    CamOsPrintf("\0017pre suspend devpass cost time:%lldus\n",
                (mi_sys_get_boot_time_in_ns() - u64TimeStampInNs) / 1000);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_DevPass_t *pstDevPassTmp;

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevPass, pstDevPassTmp, &list_of_suspend_prepared_devpass,
                                        list_in_suspended)
        {
            _MI_SYS_PM_StrInferPostSuspendDevPass(pstDevPass);
            CAM_OS_LIST_DEL_INIT(&pstDevPass->list_in_suspended);
        }
    }
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    CamOsMutexUnlock(&g_miSysPmNotifyMutex);
    return s32Ret;
}

MI_S32 MI_SYS_PM_StrPostSuspend(void)
{
    MI_U8                   u8PassId;
    MI_SYS_ModDev_t *       pstModDev;
    MI_SYS_DevPass_t *      pstDevPass;
    struct CamOsListHead_t *pos;

    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(736, "mi_post_suspend_start+");
    CamOsMutexLock(&g_miSysPmNotifyMutex);
    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(743, !pstModDev);
        for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
        {
            pstDevPass = &pstModDev->pstDevPasses[u8PassId];
            if (!pstDevPass->stInferDAGInfo.bFinalRenderRootFlag
                && !pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive)
            {
                DBG_INFO(752, "Skip NON-SelfDrive MOD%d, DEV%d, PASS%d\n", pstDevPass->pstModDev->eModuleId,
                         pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
                continue;
            }
            _MI_SYS_PM_StrInferPostSuspendDevPass(pstDevPass);
        }
    }
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    CamOsMutexUnlock(&g_miSysPmNotifyMutex);
    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(765, "mi_post_suspend_end+");
    return MI_SUCCESS;
}
