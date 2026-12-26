#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_print.h"
#include "mhal_cmdq.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_venc_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_debug.h"
#include "mi_venc_modparam.h"
#include "mi_venc_file_access.h"
#include "mi_venc_wrapper.h"
#include "mi_jpe_wrapper.h"
#include "venc_macros.h"

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) < (b) ? (b) : (a))
#endif

#define MI_VENC_DEBUG_DEV_NUM 10
#define MI_VENC_DEBUG_CHN_NUM 64

static MI_VENC_DEBUG_ModuleParam_t *gp_stVencModuleParam;
static CamProcEntry_t *             gp_pRootImplVencDir;
static MS_U32                       g_u32CtxInfoFlag;
static CamOsSpinlock_t              g_stBufFullLock;

static MI_VENC_CORE_BufFullRecord_t *_MI_VENC_DEBUG_TakeBufferFullRecord(struct CamOsListHead_t *pstListHead)
{
    MI_VENC_CORE_BufFullRecord_t *pstRecord = NULL;

    CamOsSpinLockIrqSave(&g_stBufFullLock);
    if (pstListHead->pNext && !CAM_OS_LIST_EMPTY(pstListHead))
    {
        pstRecord = CAM_OS_LIST_ENTRY(pstListHead->pNext, MI_VENC_CORE_BufFullRecord_t, list_entry_record_buf_full);
        CAM_OS_LIST_DEL_INIT(&pstRecord->list_entry_record_buf_full);
    }
    CamOsSpinUnlockIrqRestore(&g_stBufFullLock);
    return pstRecord;
}

static void _MI_VENC_DEBUG_FreeBufferFullRecords(struct CamOsListHead_t *pstListHead)
{
    MI_VENC_CORE_BufFullRecord_t *pstRecord;

    while ((pstRecord = _MI_VENC_DEBUG_TakeBufferFullRecord(pstListHead)) != NULL)
    {
        CamOsMemRelease(pstRecord);
    }
}

static void _MI_VENC_DEBUG_InitStatTimeIntvl(MI_VENC_DEBUG_StatTimeInfo_t *pstStatTimeIntvl)
{
    CamOsMemset(pstStatTimeIntvl, 0, sizeof(MI_VENC_DEBUG_StatTimeInfo_t));
    pstStatTimeIntvl->u64MinTimeInUS = -1;
}

static void _MI_VENC_DEBUG_SetProcfsOps(MI_VENC_DEBUG_ProcfsOps_t *pstProcfsOps)
{
    pstProcfsOps->mi_venc_impl_ModuleParamInit      = MI_VENC_MODPARAM_Init;
    pstProcfsOps->mi_venc_impl_ModuleParamGetHandle = MI_VENC_MODPARAM_GetHandle;
    pstProcfsOps->mi_venc_impl_IsH26xDevice         = _MI_VENC_CORE_IsH26xDev;
    pstProcfsOps->mi_venc_impl_MapMemToFile         = MI_VENC_FILE_AccessMapMemToFile;
    pstProcfsOps->mi_venc_impl_GetParamRcAdvance    = MI_VENC_IMPL_GetParamRcAdvance;
    pstProcfsOps->VencProcShowExlog                 = MI_VENC_WRAPPER_Venc50ProcShowExlog;
    pstProcfsOps->VencProcWriteDumplog              = MI_VENC_WRAPPER_Venc50ProcWriteDumplog;
    pstProcfsOps->VencProcWriteRamlog               = MI_VENC_WRAPPER_Venc50ProcWriteRamlog;
    pstProcfsOps->VencProcWriteRclog                = MI_VENC_WRAPPER_Venc50ProcWriteRclog;
    pstProcfsOps->VencProcWriteMutiRingEntryLog     = MI_VENC_WRAPPER_Venc50ProcWriteMultiRingEntryLog;
    pstProcfsOps->VencProcImplResetRiscv            = MI_VENC_WRAPPER_ResetFwFirmwave;
    pstProcfsOps->VencSetParams                     = MI_VENC_IMPL_SetParams;
    pstProcfsOps->VencGetParams                     = MI_VENC_IMPL_GetParams;
}

void *MI_VENC_DEBUG_InitProcfsParam(void)
{
    if (gp_stVencModuleParam)
    {
        gp_stVencModuleParam->u32InitCnt++;
        return gp_stVencModuleParam;
    }

    gp_stVencModuleParam = CamOsMemAlloc(sizeof(MI_VENC_DEBUG_ModuleParam_t));
    if (!gp_stVencModuleParam)
    {
        DBG_ERR(99, "Alloc venc procfs param buffer failed\n");
        return NULL;
    }
    CamOsMemset(gp_stVencModuleParam, 0, sizeof(MI_VENC_DEBUG_ModuleParam_t));
    gp_stVencModuleParam->pstVencModuleRes = MI_VENC_CORE_GetModuleRes();
    gp_stVencModuleParam->pstVencProcfsOps = CamOsMemAlloc(sizeof(MI_VENC_DEBUG_ProcfsOps_t));
    if (!gp_stVencModuleParam->pstVencProcfsOps)
    {
        DBG_ERR(110, "Alloc pstVencProcfsOps buffer failed\n");
        CamOsMemRelease(gp_stVencModuleParam);
        gp_stVencModuleParam = NULL;
        return NULL;
    }
    _MI_VENC_DEBUG_SetProcfsOps(gp_stVencModuleParam->pstVencProcfsOps);
    gp_stVencModuleParam->u32InitCnt++;
    g_u32CtxInfoFlag = 0;
    CamOsSpinInit(&g_stBufFullLock);
    return gp_stVencModuleParam;
}

void MI_VENC_DEBUG_DeInitProcfsParam(void)
{
    MI_U32 u32DevId;
    MI_U32 u32ChnId;

    if (!gp_stVencModuleParam)
    {
        return;
    }
    gp_stVencModuleParam->u32InitCnt--;
    if (gp_stVencModuleParam->u32InitCnt)
    {
        return;
    }

    if (gp_stVencModuleParam->pstVencProcfsOps)
    {
        CamOsMemRelease(gp_stVencModuleParam->pstVencProcfsOps);
        gp_stVencModuleParam->pstVencProcfsOps = NULL;
    }
    for (u32DevId = 0; u32DevId < MI_VENC_DEBUG_DEV_NUM; u32DevId++)
    {
        if (gp_stVencModuleParam->pstDbgFsDevInfo[u32DevId])
        {
            CamOsMemRelease(gp_stVencModuleParam->pstDbgFsDevInfo[u32DevId]);
            gp_stVencModuleParam->pstDbgFsDevInfo[u32DevId] = NULL;
        }
        for (u32ChnId = 0; u32ChnId < MI_VENC_DEBUG_CHN_NUM; u32ChnId++)
        {
            if (gp_stVencModuleParam->pstDbgFsChnInfo[u32DevId][u32ChnId])
            {
                CamOsMemRelease(gp_stVencModuleParam->pstDbgFsChnInfo[u32DevId][u32ChnId]);
                gp_stVencModuleParam->pstDbgFsChnInfo[u32DevId][u32ChnId] = NULL;
            }
        }
    }
    if (gp_stVencModuleParam)
    {
        CamOsMemRelease(gp_stVencModuleParam);
        gp_stVencModuleParam = NULL;
    }
}

static void _MI_VENC_DEBUG_VencVcoreClkProcShow(CamProcSeqFile_t *m, void *v)
{
    MI_VENC_WRAPPER_Venc50ProcShowVcoreClk((PROC_PRINT)CamProcSeqPrintf, m, v);
}

static void _MI_VENC_DEBUG_VencVcoreClkProcWrite(char *u8Buf, int nLen, void *v)
{
    u32 u32Rate  = 0;
    u32 u32DevId = 0;

    if (!u8Buf)
    {
        DBG_ERR(219, "ParseClockString error with NULL params\n");
        return;
    }
    CamOsSscanf(u8Buf, "%u %u", &u32Rate, &u32DevId);
    MI_VENC_WRAPPER_Venc50ProcWriteVcoreClk(u32DevId, u32Rate);
}

static void _MI_VENC_DEBUG_VencJpeClkProcShow(CamProcSeqFile_t *m, void *v)
{
    MI_JPE_WRAPPER_ShowDevClock((PROC_PRINT)CamProcSeqPrintf, m, v);
}

static void _MI_VENC_DEBUG_VencJpeClkProcWrite(char *u8Buf, int nLen, void *v)
{
    u32 u32Rate  = 0;
    u32 u32DevId = 0;

    if (!u8Buf)
    {
        DBG_ERR(273, "Clock NULL params\n");
        return;
    }
    CamOsSscanf(u8Buf, "%u %u", &u32Rate, &u32DevId);
    MI_JPE_WRAPPER_SetDevClk(u32DevId, u32Rate, 0);
}

static void _MI_VENC_DEBUG_VencShowDevInfo(CamProcSeqFile_t *m, void *v)
{
    MI_VENC_WRAPPER_ProcShowDevInfo((PROC_PRINT)CamProcSeqPrintf, m, v);
    MI_JPE_WRAPPER_ProcShowDevInfo((PROC_PRINT)CamProcSeqPrintf, m, v);
}

static void _MI_VENC_DEBUG_VencShowCtxInfo(CamProcSeqFile_t *m, void *v)
{
    MI_VENC_WRAPPER_ProcShowCtxInfo((PROC_PRINT)CamProcSeqPrintf, m, v, g_u32CtxInfoFlag & 0xfffffff);
    MI_JPE_WRAPPER_ProcShowCtxInfo((PROC_PRINT)CamProcSeqPrintf, m, v, g_u32CtxInfoFlag >> 28);
}

static void _MI_VENC_DEBUG_VencCtxInfoProcWrite(char *u8Buf, int nLen, void *v)
{
    if (!u8Buf)
    {
        DBG_ERR(310, "CtxFlag NULL params\n");
        return;
    }
    CamOsSscanf(u8Buf, "%x", &g_u32CtxInfoFlag);
    CamOsPrintf("[%s %d]Flag:0x%x\n", __FUNCTION__, 314, g_u32CtxInfoFlag);
}

static void _MI_VENC_DEBUG_VencVenParaCfgProcShow(CamProcSeqFile_t *m, void *v)
{
    MI_VENC_WRAPPER_Venc50ProcShowVenParaCfgPath((PROC_PRINT)CamProcSeqPrintf, m, v);
}

static void _MI_VENC_DEBUG_VencVenParaCfgProcWrite(char *u8Buf, int nLen, void *v)
{
    u8                     u8RcReg[128] = {0};
    u8                     u8Path[128]  = {0};
    u32                    u32DevId     = 0;
    u32                    u32ChnId     = 0;
    int                    s32Ret;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_CORE_DevRes_t *pstDevRes;

    if (!u8Buf)
    {
        DBG_ERR(330, "ven para cfg NULL params\n");
        return;
    }
    if (CamOsStrstr(u8Buf, "default_path ") && CamOsSscanf(u8Buf, "%127s %127s", u8RcReg, u8Path) == 2)
    {
        MI_VENC_WRAPPER_SetRcCfgPath(u8Path);
        return;
    }
    if (CamOsStrstr(u8Buf, "update_path ") && CamOsSscanf(u8Buf, "%127s %127s %u %u", u8RcReg, u8Path, &u32DevId, &u32ChnId) == 4)
    {
        pstDevRes = MI_VENC_CORE_GetDevResHandle(u32DevId);
        pstChnRes = MI_VENC_CORE_GetChnResHandle(u32DevId, u32ChnId);
        if (!pstChnRes)
        {
            DBG_ERR(347, "dev %u chn %u not exist\n", u32DevId, u32ChnId);
            return;
        }
        MI_VENC_DEV_LOCK(pstDevRes);
        CamOsMutexLock(&pstChnRes->stMutexLock);
        s32Ret = MI_VENC_WRAPPER_Venc50ProcWriteVenParaCfgUpdatePath(u32DevId, u32ChnId, u8RcReg, u8Path);
        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        MI_VENC_DEV_UNLOCK(pstDevRes);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(357, "dev %u chn %u update path failed\n", u32DevId, u32ChnId);
        }
        return;
    }
    if (CamOsStrstr(u8Buf, "output_path ") && CamOsSscanf(u8Buf, "%127s %127s %u %u", u8RcReg, u8Path, &u32DevId, &u32ChnId) == 4)
    {
        pstDevRes = MI_VENC_CORE_GetDevResHandle(u32DevId);
        pstChnRes = MI_VENC_CORE_GetChnResHandle(u32DevId, u32ChnId);
        if (!pstChnRes)
        {
            DBG_ERR(367, "dev %u chn %u not exist\n", u32DevId, u32ChnId);
            return;
        }
        MI_VENC_DEV_LOCK(pstDevRes);
        CamOsMutexLock(&pstChnRes->stMutexLock);
        s32Ret = MI_VENC_WRAPPER_Venc50ProcWriteVenParaCfgOutputPath(u32DevId, u32ChnId, u8RcReg, u8Path);
        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        MI_VENC_DEV_UNLOCK(pstDevRes);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(377, "dev %u chn %u update output_path failed\n", u32DevId, u32ChnId);
        }
        return;
    }
    DBG_ERR(382, "Wrong tag: please cat /proc/mi_modules/mi_venc/debug_hal/rc_cfg_path to see how to use\n");
}

void MI_VENC_DEBUG_InitProcFs(void)
{
    void *pProcfsParam;

    gp_pRootImplVencDir = MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_VENC);
    if (!gp_pRootImplVencDir)
    {
        return;
    }
    CamProcCreate("ven_clock", gp_pRootImplVencDir, _MI_VENC_DEBUG_VencVcoreClkProcShow, _MI_VENC_DEBUG_VencVcoreClkProcWrite, NULL);
    CamProcCreate("jpe_clock", gp_pRootImplVencDir, _MI_VENC_DEBUG_VencJpeClkProcShow, _MI_VENC_DEBUG_VencJpeClkProcWrite, NULL);
    CamProcCreate("dev_info", gp_pRootImplVencDir, _MI_VENC_DEBUG_VencShowDevInfo, NULL, NULL);
    CamProcCreate("ctx_info", gp_pRootImplVencDir, _MI_VENC_DEBUG_VencShowCtxInfo, _MI_VENC_DEBUG_VencCtxInfoProcWrite, NULL);
    CamProcCreate("ven_para_cfg", gp_pRootImplVencDir, _MI_VENC_DEBUG_VencVenParaCfgProcShow, _MI_VENC_DEBUG_VencVenParaCfgProcWrite, NULL);
    pProcfsParam = MI_VENC_DEBUG_InitProcfsParam();
    if (pProcfsParam)
    {
        g_miSysInternalApis.mi_sys_DebugInitMod(E_MI_MODULE_ID_VENC, pProcfsParam);
    }
}

void MI_VENC_DEBUG_DeinitProcFs(void)
{
    CamProcRemoveEntry("ven_clock", gp_pRootImplVencDir);
    CamProcRemoveEntry("jpe_clock", gp_pRootImplVencDir);
    CamProcRemoveEntry("dev_info", gp_pRootImplVencDir);
    CamProcRemoveEntry("ctx_info", gp_pRootImplVencDir);
    CamProcRemoveEntry("ven_para_cfg", gp_pRootImplVencDir);
    MI_VENC_DEBUG_DeInitProcfsParam();
}

void MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DEBUG_FlowId_e eFlowId)
{
    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(439, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(445, "Invalid channel id:%d\n", VeChn);
        return;
    }
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bEnableFlowStat)
    {
        MI_VENC_DEBUG_StatTimeInfo_t *pstStatTimeIntvl =
            &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astFlowStatTimeIntvl[eFlowId];

        pstStatTimeIntvl->u64CurTimeInUS = _mi_sys_GetBootTimeInNs() / 1000;
        if (pstStatTimeIntvl->u64CurTimeInUS > pstStatTimeIntvl->u64PreTimeInUS && pstStatTimeIntvl->u64PreTimeInUS)
        {
            pstStatTimeIntvl->u64DiffTimeInUS = pstStatTimeIntvl->u64CurTimeInUS - pstStatTimeIntvl->u64PreTimeInUS;
            pstStatTimeIntvl->u64MinTimeInUS  = MIN(pstStatTimeIntvl->u64DiffTimeInUS, pstStatTimeIntvl->u64MinTimeInUS);
            pstStatTimeIntvl->u64MaxTimeInUS  = MAX(pstStatTimeIntvl->u64DiffTimeInUS, pstStatTimeIntvl->u64MaxTimeInUS);
            pstStatTimeIntvl->u64SumTimeInUS += pstStatTimeIntvl->u64DiffTimeInUS;
            pstStatTimeIntvl->u64StatCnt++;
            pstStatTimeIntvl->u64AvgTimeInUS = pstStatTimeIntvl->u64SumTimeInUS / pstStatTimeIntvl->u64StatCnt;
        }
        pstStatTimeIntvl->u64PreTimeInUS = pstStatTimeIntvl->u64CurTimeInUS;
    }
}

void MI_VENC_DEBUG_StartRecordStatTimeIntvl(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DEBUG_FlowId_e eFlowId)
{
    MI_VENC_DEBUG_StatTimeInfo_t *pstStatTimeIntvl;
    MI_BOOL                       bEnableTimeStat;

    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(481, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(487, "Invalid channel id:%d\n", VeChn);
        return;
    }
    if (eFlowId != E_MI_VENC_FLOW_ID_ENQUEUE_TO_ISR)
    {
        pstStatTimeIntvl = &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astFlowStatTimeIntvl[eFlowId];
        bEnableTimeStat  = gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bEnableFlowStat;
    }
    else
    {
        pstStatTimeIntvl = &gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->stFlowStatTimeIntvl;
        bEnableTimeStat  = gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->bEnableFlowStat;
    }
    if (pstStatTimeIntvl && bEnableTimeStat)
    {
        pstStatTimeIntvl->u64PreTimeInUS = _mi_sys_GetBootTimeInNs() / 1000;
        pstStatTimeIntvl->bStartRecord   = TRUE;
    }
}

void MI_VENC_DEBUG_EndRecordStatTimeIntvl(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DEBUG_FlowId_e eFlowId)
{
    MI_VENC_DEBUG_StatTimeInfo_t *pstStatTimeIntvl;
    MI_BOOL                       bEnableTimeStat;

    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(518, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(524, "Invalid channel id:%d\n", VeChn);
        return;
    }
    if (eFlowId != E_MI_VENC_FLOW_ID_ENQUEUE_TO_ISR)
    {
        pstStatTimeIntvl = &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astFlowStatTimeIntvl[eFlowId];
        bEnableTimeStat  = gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bEnableFlowStat
                          && gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astFlowStatTimeIntvl[eFlowId].bStartRecord;
    }
    else
    {
        pstStatTimeIntvl = &gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->stFlowStatTimeIntvl;
        bEnableTimeStat  = gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->bEnableFlowStat
                          && gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->stFlowStatTimeIntvl.bStartRecord;
    }
    if (pstStatTimeIntvl && bEnableTimeStat)
    {
        pstStatTimeIntvl->u64CurTimeInUS = _mi_sys_GetBootTimeInNs() / 1000;
        if (pstStatTimeIntvl->u64CurTimeInUS > pstStatTimeIntvl->u64PreTimeInUS && pstStatTimeIntvl->u64PreTimeInUS)
        {
            pstStatTimeIntvl->u64DiffTimeInUS = pstStatTimeIntvl->u64CurTimeInUS - pstStatTimeIntvl->u64PreTimeInUS;
            pstStatTimeIntvl->u64MinTimeInUS  = MIN(pstStatTimeIntvl->u64DiffTimeInUS, pstStatTimeIntvl->u64MinTimeInUS);
            pstStatTimeIntvl->u64MaxTimeInUS  = MAX(pstStatTimeIntvl->u64DiffTimeInUS, pstStatTimeIntvl->u64MaxTimeInUS);
            pstStatTimeIntvl->u64SumTimeInUS += pstStatTimeIntvl->u64DiffTimeInUS;
            pstStatTimeIntvl->u64StatCnt++;
            pstStatTimeIntvl->u64AvgTimeInUS = pstStatTimeIntvl->u64SumTimeInUS / pstStatTimeIntvl->u64StatCnt;
        }
        pstStatTimeIntvl->bStartRecord = FALSE;
    }
}

void MI_VENC_DEBUG_UpdateStatTimeInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_CHNOPS_e eOps, MI_U32 u32PipelinelatencyInUS)
{
    MI_VENC_DEBUG_StatTimeInfo_t *pstStatTimeInfo;

    if (eOps >= 1)
    {
        return;
    }
    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(572, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(578, "Invalid channel id:%d\n", VeChn);
        return;
    }
    pstStatTimeInfo                  = &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astContentPipeDelayInUS[eOps];
    pstStatTimeInfo->u64DiffTimeInUS = u32PipelinelatencyInUS;
    pstStatTimeInfo->u64MinTimeInUS  = MIN(pstStatTimeInfo->u64DiffTimeInUS, pstStatTimeInfo->u64MinTimeInUS);
    pstStatTimeInfo->u64MaxTimeInUS  = MAX(pstStatTimeInfo->u64DiffTimeInUS, pstStatTimeInfo->u64MaxTimeInUS);
    pstStatTimeInfo->u64SumTimeInUS += pstStatTimeInfo->u64DiffTimeInUS;
    pstStatTimeInfo->u64StatCnt++;
    pstStatTimeInfo->u64AvgTimeInUS = pstStatTimeInfo->u64SumTimeInUS / pstStatTimeInfo->u64StatCnt;
}

void MI_VENC_DEBUG_GetStatTimeInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DEBUG_FlowId_e eFlowId, MI_VENC_DEBUG_StatTimeInfo_t *pstDstTimeInfo)
{
    MI_VENC_DEBUG_StatTimeInfo_t *pstSrcTimeInfo;
    MI_BOOL                       bEnableTimeStat;

    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(601, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(607, "Invalid channel id:%d\n", VeChn);
        return;
    }
    if (eFlowId != E_MI_VENC_FLOW_ID_ENQUEUE_TO_ISR)
    {
        pstSrcTimeInfo  = &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astFlowStatTimeIntvl[eFlowId];
        bEnableTimeStat = gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bEnableFlowStat;
    }
    else
    {
        pstSrcTimeInfo  = &gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->stFlowStatTimeIntvl;
        bEnableTimeStat = gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->bEnableFlowStat;
    }
    if (pstSrcTimeInfo && bEnableTimeStat)
    {
        CamOsMemcpy(pstDstTimeInfo, pstSrcTimeInfo, sizeof(MI_VENC_DEBUG_StatTimeInfo_t));
    }
}

void MI_VENC_DEBUG_InitFlowStatTimeIntvl(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    int                    i;
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(636, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(642, "Invalid channel id:%d\n", VeChn);
        return;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes)
    {
        DBG_ERR(649, "pstChnRes is NULL\n", pstChnRes);
        return;
    }
    for (i = 0; i < E_MI_VENC_FLOW_ID_MAX; i++)
    {
        _MI_VENC_DEBUG_InitStatTimeIntvl(&gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astFlowStatTimeIntvl[i]);
    }
}

void MI_VENC_DEBUG_InitStatTimeInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_IMPL_CHNOPS_e eOps;

    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(667, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(673, "Invalid channel id:%d\n", VeChn);
        return;
    }
    for (eOps = 0; eOps < 1; eOps++)
    {
        CamOsMemset(&gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astContentPipeDelayInUS[eOps], 0,
                    sizeof(MI_VENC_DEBUG_StatTimeInfo_t));
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astContentPipeDelayInUS[eOps].u64MinTimeInUS = -1;
    }
}

static void _MI_VENC_DEBUG_DumpPhys(char *pszPath, MI_PHY phyAddr, MI_U32 u32Size)
{
    void *pVirtAddr = g_miSysInternalApis.mi_sys_Vmap(phyAddr, u32Size, TRUE);

    if (!pVirtAddr)
    {
        DBG_ERR(716, "map 0x%llx size 0x%x for %s failed\n", phyAddr, u32Size, pszPath);
        return;
    }
    MI_VENC_FILE_AccessMapMemToFile(pszPath, pVirtAddr, u32Size, NULL);
    MI_VENC_DRVCFG_MiSysVFlushInvCache(pVirtAddr, u32Size);
    g_miSysInternalApis.mi_sys_UnVmap(pVirtAddr);
}

void MI_VENC_DEBUG_DumpInputBufIfOutputRaised(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_EncResult_t *pstEncResult)
{
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(695, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(701, "Invalid channel id:%d\n", VeChn);
        return;
    }
    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (((pstEncResult->u32OutputBufUsed >= pstChnRes->u32PrevSize * 2 && pstEncResult->stFrameInfo.eRefType)
         || (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32DumpBigInEncSize
             && pstEncResult->u32OutputBufUsed >= gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32DumpBigInEncSize))
        && gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpBigIn > 0)
    {
        char   szFn[128] = {0};
        MI_U64 u64Pts    = 0;

        g_miSysInternalApis.mi_sys_GetCurPts(&u64Pts);
        CamOsSnprintf(szFn, sizeof(szFn), "%s/input_big_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.yuv",
                      gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpBigInPath, pstChnRes->stInputBufInfo.u16Width,
                      pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                      (MI_U32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
        _MI_VENC_DEBUG_DumpPhys(szFn, pstChnRes->stInputBufInfo.phyAddr[0], pstChnRes->stInputBufInfo.u32BufSize);
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpBigIn--;
    }
}

void MI_VENC_DEBUG_DumpInputBuf(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(743, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(749, "Invalid channel id:%d\n", VeChn);
        return;
    }
    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpIn > 0)
    {
        char   szFn[128] = {0};
        MI_U64 u64Pts    = 0;

        g_miSysInternalApis.mi_sys_GetCurPts(&u64Pts);
        if (pstChnRes->stInputBufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            CamOsSnprintf(szFn, sizeof(szFn), "%s/input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.yuv",
                          gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_U32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
            _MI_VENC_DEBUG_DumpPhys(szFn, pstChnRes->stInputBufInfo.phyAddr[0], pstChnRes->stInputBufInfo.u32BufSize);
        }
        else if (pstChnRes->stInputBufInfo.eBufType == E_MI_SYS_BUFDATA_FBC)
        {
            MI_PHY phyYPayload;
            MI_U32 u32SizeYPayload;
            MI_PHY phyUvPayload;
            MI_U32 u32SizeUvPayload;
            MI_PHY phyYHeader;
            MI_U32 u32SizeYHeader;
            MI_PHY phyUvHeader;
            MI_U32 u32SizeUvHeader;

            DBG_WRN(789,
                    "dev%u chn%u phyAddr(0x%llx 0x%llx) u32BufSize:0x%x phyFbcTableAddr(0x%llx 0x%llx) u32FbcTableSize(0x%x "
                    "0x%x)\n",
                    pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->stInputBufInfo.phyAddr[0],
                    pstChnRes->stInputBufInfo.phyAddr[1], pstChnRes->stInputBufInfo.u32BufSize,
                    pstChnRes->stInputBufInfo.phyFbcTableAddr[0], pstChnRes->stInputBufInfo.phyFbcTableAddr[1],
                    pstChnRes->stInputBufInfo.u32FbcTableSize[0], pstChnRes->stInputBufInfo.u32FbcTableSize[1]);
            phyYPayload      = pstChnRes->stInputBufInfo.phyAddr[0];
            phyUvPayload     = pstChnRes->stInputBufInfo.phyAddr[1];
            u32SizeYPayload  = phyUvPayload - phyYPayload;
            u32SizeUvPayload = pstChnRes->stInputBufInfo.u32BufSize - u32SizeYPayload;
            phyYHeader       = pstChnRes->stInputBufInfo.phyFbcTableAddr[0];
            u32SizeYHeader   = pstChnRes->stInputBufInfo.u32FbcTableSize[0];
            phyUvHeader      = pstChnRes->stInputBufInfo.phyFbcTableAddr[1];
            u32SizeUvHeader  = pstChnRes->stInputBufInfo.u32FbcTableSize[1];
            DBG_WRN(806,
                    "dev%u chn%u YPayload(0x%llx 0x%x) UvPayload(0x%llx 0x%x) YHeader(0x%llx 0x%x) UvHeader(0x%llx 0x%x)\n",
                    pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, phyYPayload, u32SizeYPayload, phyUvPayload,
                    u32SizeUvPayload, phyYHeader, u32SizeYHeader, phyUvHeader, u32SizeUvHeader);

            CamOsSnprintf(szFn, sizeof(szFn), "%s/y_payload_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin",
                          gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_U32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
            _MI_VENC_DEBUG_DumpPhys(szFn, phyYPayload, u32SizeYPayload);

            CamOsSnprintf(szFn, sizeof(szFn), "%s/uv_payload_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin",
                          gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_U32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
            _MI_VENC_DEBUG_DumpPhys(szFn, phyUvPayload, u32SizeUvPayload);

            CamOsSnprintf(szFn, sizeof(szFn), "%s/y_header_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin",
                          gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_U32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
            _MI_VENC_DEBUG_DumpPhys(szFn, phyYHeader, u32SizeYHeader);

            CamOsSnprintf(szFn, sizeof(szFn), "%s/uv_header_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin",
                          gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_U32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
            _MI_VENC_DEBUG_DumpPhys(szFn, phyUvHeader, u32SizeUvHeader);
        }
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpIn--;
    }
}

void MI_VENC_DEBUG_DumpOutputBuf(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_TaskInfo_t *pstTaskInfo, MI_VENC_IMPL_EncResult_t *pstEncResult, MI_BOOL bBspRingEnable)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U64                 u64Pts = 0;

    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(873, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(879, "Invalid channel id:%d\n", VeChn);
        return;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes)
    {
        DBG_ERR(886, "pstChnRes is NULL\n", pstChnRes);
        return;
    }
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bStartDumpOut)
    {
        char                          szFn[128] = {0};
        MI_VENC_CORE_BufFullRecord_t *pstRecord;
        void *                        ppstDumpOutFd       = NULL;
        MI_U64                        phyCurrOutBuf       = pstEncResult->phyOutputBuf;
        MI_U32                        u32CurrOutBufSize   = pstEncResult->u32OutputBufUsed - pstTaskInfo->u32HasEncodeSize;
        MI_VENC_IMPL_Buffer_t *       pstOutputEsRringBuf = &pstTaskInfo->stOutputEsRringBuf;
        void *                        pVirtualAddress;
        MI_U32                        u32TailSpaceSize;
        MI_U32                        u32Size;

        if (MI_VENC_CORE_IsJpegDevice(VeDev))
        {
            g_miSysInternalApis.mi_sys_GetCurPts(&u64Pts);
            CamOsSnprintf(szFn, sizeof(szFn), "%s%llu.jpg", gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpOutPath, u64Pts);
        }
        else
        {
            CamOsSnprintf(szFn, sizeof(szFn), "%s", gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpOutPath);
            ppstDumpOutFd = &pstChnRes->pstDumpOutFd;
            if (!pstChnRes->pstDumpOutFd)
            {
                pstChnRes->pstDumpOutFd = MI_VENC_FILE_AccessOpenFile(szFn, 0x40c040c, 0x1a4);
                if (!pstChnRes->pstDumpOutFd)
                {
                    ppstDumpOutFd = NULL;
                }
            }
        }
        if (bBspRingEnable)
        {
            pVirtualAddress = pstOutputEsRringBuf->pVirtualAddress + (phyCurrOutBuf - pstOutputEsRringBuf->u64phyAddress);
            if (phyCurrOutBuf + u32CurrOutBufSize > pstOutputEsRringBuf->u64phyAddress + pstOutputEsRringBuf->u32Size)
            {
                u32TailSpaceSize = pstOutputEsRringBuf->u64phyAddress + pstOutputEsRringBuf->u32Size - phyCurrOutBuf;
                MI_VENC_FILE_AccessMapMemToFile(szFn, pVirtualAddress, u32TailSpaceSize, ppstDumpOutFd);
                u32Size = u32CurrOutBufSize - u32TailSpaceSize;
                MI_VENC_FILE_AccessMapMemToFile(szFn, pstOutputEsRringBuf->pVirtualAddress, u32Size, ppstDumpOutFd);
            }
            else
            {
                MI_VENC_FILE_AccessMapMemToFile(szFn, pVirtualAddress, u32CurrOutBufSize, ppstDumpOutFd);
            }
        }
        else
        {
            while ((pstRecord = _MI_VENC_DEBUG_TakeBufferFullRecord(
                        &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->list_head_record_buf_full))
                   != NULL)
            {
                MI_VENC_FILE_AccessMapMemToFile(szFn, pstRecord->VA_In_Kernel, pstRecord->u32Length, ppstDumpOutFd);
                CamOsMemRelease(pstRecord);
            }
            if (pstTaskInfo->stNextFreeSpace.u32Length)
            {
                MI_VENC_FILE_AccessMapMemToFile(szFn, pstTaskInfo->stNextFreeSpace.VA_In_Kernel, pstTaskInfo->stNextFreeSpace.u32Length, ppstDumpOutFd);
            }
        }
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut--;
        if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut == 0)
        {
            gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bStartDumpOut = FALSE;
            if (pstChnRes->pstDumpOutFd)
            {
                MI_VENC_FILE_AccessCloseFile(pstChnRes->pstDumpOutFd);
                pstChnRes->pstDumpOutFd = NULL;
            }
            DBG_WRN(977, "dev%u chn%u finish to dump output\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        }
    }
}

void MI_VENC_DEBUG_ShowOutInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(990, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(996, "Invalid channel id:%d\n", VeChn);
        return;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bEnableDumpRecordInfo)
    {
        CamOsPrintf("dev%u chn%u show output record info\n", VeDev, VeChn);
        g_miSysInternalApis.mi_sys_RingPoolDumpRecordInfo(pstChnRes->hRingPoolHandle);
    }
}

void MI_VENC_DEBUG_DumpCustMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *     pstChnRes;
    MI_U32                      index, u8DumpNum;
    MI_U64                      u64pts = 0;
    MI_PHY                      phyAddr;
    MI_U32                      u32BufSize;
    char                        szFn[128];
    void *                      pVirAddr;
    MI_VENC_CORE_VencRoiAres_t *pstVencRoiAres;

    if (!gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpCustMap)
    {
        return;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    g_miSysInternalApis.mi_sys_GetCurPts(&u64pts);
    pstVencRoiAres = &pstChnRes->stRoiAresCfg.stVencRoiAres;
    u8DumpNum      = pstVencRoiAres->u8SmartVcEn ? 2 : 1;
    for (index = 0; index < u8DumpNum; index++)
    {
        if (!pstChnRes->pstLastCustMapHwUse[index])
        {
            continue;
        }
        u32BufSize = pstChnRes->pstLastCustMapHwUse[index]->u32Size;
        phyAddr    = pstChnRes->pstLastCustMapHwUse[index]->phyAddr;
        pVirAddr   = pstChnRes->pstLastCustMapHwUse[index]->pVirAddr;
        CamOsSnprintf(szFn, sizeof(szFn), "%s/cust_map_dev%02d_chn%02d_seq%03d_pts%x_%d.bin",
                      gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpCustMapPath, pstChnRes->pstDevRes->u32DevId,
                      pstChnRes->u32ChnId, (MI_U32)pstChnRes->u64SeqNum, (MI_U32)u64pts, index);
        DBG_WRN(1048, "dump CustMap%d phy[0x%llx] virt[0x%px] size[0x%x]\n", index, phyAddr, pVirAddr, u32BufSize);
        MI_VENC_FILE_AccessMapMemToFile(szFn, pVirAddr, u32BufSize, NULL);
    }
    gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpCustMap--;
}

void MI_VENC_DEBUG_UpdateForceResetFrameCount(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(1062, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(1068, "Invalid channel id:%d\n", VeChn);
        return;
    }
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bForceReset)
    {
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetTotalCount++;
    }
}

MI_BOOL MI_VENC_DEBUG_NeedForceReset(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *  pstChnRes;
    MI_VENC_CORE_TaskInfo_t *pstFirstTaskInfoOfChn;
    MI_VENC_CORE_TaskInfo_t *pstFirstTaskInfoOfDev;

    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(1088, "Invalid device id:%d\n", VeDev);
        return FALSE;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(1094, "Invalid channel id:%d\n", VeChn);
        return FALSE;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    pstFirstTaskInfoOfChn = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_CORE_TaskInfo_t, list_entry_task_info);
    pstFirstTaskInfoOfDev = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->pstDevRes->list_head_task_info_of_device, MI_VENC_CORE_TaskInfo_t,
                                                    list_entry_task_info_of_device);
    if (pstFirstTaskInfoOfChn == pstFirstTaskInfoOfDev && gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bForceReset
        && gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetCriticalCount
        && gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetTotalCount
                   % gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetCriticalCount
               == 0)
    {
        CamOsPrintf("[%s %d]u32ForceReset Count=%d,%d\n", __FUNCTION__, 1114,
                    gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetTotalCount,
                    gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetCriticalCount);
        return TRUE;
    }
    return FALSE;
}

MI_BOOL MI_VENC_DEBUG_IsProcfsEnableRecover(mi_venc_DevId_e eDevId)
{
    if (eDevId != E_MI_VENC_DEV_ID_H26X && eDevId != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(1128, "Invalid device id:%d\n", eDevId);
        return FALSE;
    }
    return gp_stVencModuleParam->pstDbgFsDevInfo[eDevId]->s32EnableRecover > 0;
}

void MI_VENC_DEBUG_DumpMhalRegWhenHang(mi_venc_DevId_e eDevId) {}

MI_S32 MI_VENC_DEBUG_AllocDevDbgFsInfoHandle(MI_VENC_DEV VeDev)
{
    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(1169, "Invalid device id:%d\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if (!gp_stVencModuleParam->pstDbgFsDevInfo[VeDev])
    {
        gp_stVencModuleParam->pstDbgFsDevInfo[VeDev] = CamOsMemAlloc(sizeof(MI_VENC_DEBUG_DbgFsDevInfo_t));
        if (!gp_stVencModuleParam->pstDbgFsDevInfo[VeDev])
        {
            DBG_WRN(1179, "dev%u g_pstDbgFsDevInfo mem alloc failed\n", VeDev);
            return MI_ERR_VENC_NOMEM;
        }
        CamOsMemset(gp_stVencModuleParam->pstDbgFsDevInfo[VeDev], 0, sizeof(MI_VENC_DEBUG_DbgFsDevInfo_t));
    }
    gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->s32EnableRecover = 1;
    return MI_SUCCESS;
}

void MI_VENC_DEBUG_FreeDevDbgFsInfoHandle(MI_VENC_DEV VeDev)
{
    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(1195, "Invalid device id:%d\n", VeDev);
        return;
    }
    if (gp_stVencModuleParam->pstDbgFsDevInfo[VeDev])
    {
        CamOsMemRelease(gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]);
        gp_stVencModuleParam->pstDbgFsDevInfo[VeDev] = NULL;
    }
}

MI_S32 MI_VENC_DEBUG_AllocChnDbgFsInfoHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(1212, "Invalid device id:%d\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(1218, "Invalid channel id:%d\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    if (!gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn])
    {
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn] = CamOsMemAlloc(sizeof(MI_VENC_DEBUG_DbgFsChnInfo_t));
        if (!gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn])
        {
            DBG_WRN(1228, "dev%u chn%d g_pstDbgFsChnInfo mem alloc failed\n", VeDev, VeChn);
            return MI_ERR_VENC_NOMEM;
        }
        CamOsMemset(gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn], 0, sizeof(MI_VENC_DEBUG_DbgFsChnInfo_t));
    }
    return MI_SUCCESS;
}

void MI_VENC_DEBUG_FreeChnDbgFsInfoHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(1243, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(1249, "Invalid channel id:%d\n", VeChn);
        return;
    }
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn])
    {
        _MI_VENC_DEBUG_FreeBufferFullRecords(&gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->list_head_record_buf_full);
        CamOsMemRelease(gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]);
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn] = NULL;
    }
}

void MI_VENC_DEBUG_SetStartDumpOut(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(1266, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(1272, "Invalid channel id:%d\n", VeChn);
        return;
    }
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut)
    {
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bStartDumpOut = TRUE;
    }
}

void MI_VENC_DEBUG_InitBufferFullRecordList(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(1288, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(1294, "Invalid channel id:%d\n", VeChn);
        return;
    }
    CAM_OS_INIT_LIST_HEAD(&gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->list_head_record_buf_full);
}

void MI_VENC_DEBUG_AddBufferFullRecord(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, struct CamOsListHead_t *pListHead)
{
    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(1310, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(1316, "Invalid channel id:%d\n", VeChn);
        return;
    }
    CamOsSpinLockIrqSave(&g_stBufFullLock);
    CAM_OS_LIST_ADD_TAIL(pListHead, &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->list_head_record_buf_full);
    CamOsSpinUnlockIrqRestore(&g_stBufFullLock);
}

void MI_VENC_DEBUG_DelBufferFullRecord(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(1335, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(1341, "Invalid channel id:%d\n", VeChn);
        return;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes)
    {
        DBG_ERR(1348, "pstChnRes is NULL\n", pstChnRes);
        return;
    }
    _MI_VENC_DEBUG_FreeBufferFullRecords(&gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->list_head_record_buf_full);
}

MI_BOOL MI_VENC_DEBUG_IsDropInputTask(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(1376, "Invalid device id:%d\n", VeDev);
        return FALSE;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(1382, "Invalid channel id:%d\n", VeChn);
        return FALSE;
    }
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bDropInputTask;
}

MI_BOOL MI_VENC_DEBUG_IsDropOutputTask(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(1399, "Invalid device id:%d\n", VeDev);
        return FALSE;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(1405, "Invalid channel id:%d\n", VeChn);
        return FALSE;
    }
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bDropOutputTask;
}

MI_BOOL MI_VENC_DEBUG_IsDumpOut(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(1421, "Invalid device id:%d\n", VeDev);
        return FALSE;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(1427, "Invalid channel id:%d\n", VeChn);
        return FALSE;
    }
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut > 0;
}

MI_BOOL MI_VENC_DEBUG_IsFrcChangedDumpMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (VeDev != E_MI_VENC_DEV_ID_H26X && VeDev != E_MI_VENC_DEV_ID_JPEG)
    {
        DBG_ERR(1444, "Invalid device id:%d\n", VeDev);
        return FALSE;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(1450, "Invalid channel id:%d\n", VeChn);
        return FALSE;
    }
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpIn > 0
           || gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut > 0
           || gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpBigIn > 0
           || gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpCustMap > 0;
}
