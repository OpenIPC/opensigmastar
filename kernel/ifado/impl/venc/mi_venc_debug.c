#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../interface/include/internal/kernel/mi_device.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/venc/mi_venc_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_debug.h"
#include "inc/file_access.h"
#include "inc/mi_venc_modparam.h"
#include "hal_common/drv/pub/mi_venc_wrapper.h"
#include "hal_common/drv/pub/mi_jpe_wrapper.h"

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) < (b) ? (b) : (a))
#endif

MI_BOOL IS_PRINT_MATCH_venc(int level, const char *file, const char *func);

#define MI_PRINT_MATCH IS_PRINT_MATCH_venc

static u32                           g_u32CtxInfoFlag;
static MI_VENC_DEBUG_ModuleParam_t *gp_stVencModuleParam;
static CamProcEntry_t *              g_pRootHalVencDir;

static void _MI_VENC_DEBUG_InitStatTimeIntvl(MI_VENC_DEBUG_StatTimeInfo_t *pstStatTimeIntvl)
{
    CamOsMemset(pstStatTimeIntvl, 0, sizeof(MI_VENC_DEBUG_StatTimeInfo_t));
    pstStatTimeIntvl->u64MinTimeInUS = -1;
}

void _MI_VENC_DEBUG_SetProcfsOps(MI_VENC_DEBUG_ProcfsOps_t *pstProcfsOps)
{
    pstProcfsOps->mi_venc_impl_ModuleParamInit      = MI_VENC_MODPARAM_Init;
    pstProcfsOps->mi_venc_impl_ModuleParamGetHandle = MI_VENC_MODPARAM_GetHandle;
    pstProcfsOps->mi_venc_impl_IsH26xDevice         = MI_VENC_CORE_IsH26xDevice;
    pstProcfsOps->mi_venc_impl_MapMemToFile         = _MI_VENC_MapMemToFile;
    pstProcfsOps->mi_venc_impl_GetParamRcAdvance    = MI_VENC_IMPL_GetParamRcAdvance;
    pstProcfsOps->mi_jpe_wrapper_GetParamRc         = NULL;
    pstProcfsOps->VencProcShowExlog                 = MI_VENC_Wrapper_Venc50ProcShowExlog;
    pstProcfsOps->VencProcWriteRamlog               = MI_VENC_Wrapper_Venc50ProcWriteRamlog;
    pstProcfsOps->VencProcWriteRclog                = MI_VENC_Wrapper_Venc50ProcWriteRclog;
    pstProcfsOps->VencProcWriteMultiRingEntryLog    = MI_VENC_Wrapper_Venc50ProcWriteMultiRingEntryLog;
    pstProcfsOps->VencResetFirmware                 = MI_VENC_Wrapper_ResetFwFirmwave;
    pstProcfsOps->VencProcShowLogCtrl               = MI_VENC_Wrapper_Venc50ProcShowLogCtl;
    pstProcfsOps->VencProcWriteLogCtrl              = MI_VENC_Wrapper_Venc50ProcWriteLogCtl;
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
        DBG_ERR(102, "Alloc venc procfs param buffer failed\n");
        return NULL;
    }
    CamOsMemset(gp_stVencModuleParam, 0, sizeof(MI_VENC_DEBUG_ModuleParam_t));
    gp_stVencModuleParam->pstVencModuleRes = MI_VENC_CORE_GetModuleRes();
    gp_stVencModuleParam->pstVencProcfsOps = CamOsMemAlloc(sizeof(MI_VENC_DEBUG_ProcfsOps_t));
    if (!gp_stVencModuleParam->pstVencProcfsOps)
    {
        DBG_ERR(113, "Alloc pstVencProcfsOps buffer failed\n");
        CamOsMemRelease(gp_stVencModuleParam);
        gp_stVencModuleParam = NULL;
        return NULL;
    }
    _MI_VENC_DEBUG_SetProcfsOps(gp_stVencModuleParam->pstVencProcfsOps);
    gp_stVencModuleParam->u32InitCnt++;
    g_u32CtxInfoFlag = 0;
    return gp_stVencModuleParam;
}

void MI_VENC_DEBUG_DeInitProcfsParam(void)
{
    MI_U32 u32DevId;
    MI_U32 u32ChnId;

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

static void _VencVcoreClkProcShow(CamProcSeqFile_t *m, void *v)
{
    MI_VENC_Wrapper_Venc50ProcShowVcoreClk((PROC_PRINT)CamProcSeqPrintf, m, v);
}

static void _VencVcoreClkProcWrite(char *u8Buf, int nLen, void *v)
{
    u32 u32Rate  = 0;
    u32 u32DevId = 0;

    if (!u8Buf)
    {
        DBG_ERR(219, "ParseClockString error with NULL params\n");
        return;
    }
    CamOsSscanf(u8Buf, "%u %u", &u32Rate, &u32DevId);
    MI_VENC_Wrapper_Venc50ProcWriteVcoreClk(u32DevId, u32Rate);
}

static void _VencJpeClkProcShow(CamProcSeqFile_t *m, void *v)
{
    MI_VENC_Wrapper_ShowJpeClock((PROC_PRINT)CamProcSeqPrintf, m, v);
}

static void _VencJpeClkProcWrite(char *u8Buf, int nLen, void *v)
{
    u32 u32Rate  = 0;
    u32 u32DevId = 0;

    if (!u8Buf)
    {
        DBG_ERR(269, "Clock NULL params\n");
        return;
    }
    CamOsSscanf(u8Buf, "%u %u", &u32Rate, &u32DevId);
    MI_VENC_Wrapper_SetJpeClock(u32DevId, u32Rate);
}

static void _VencShowDevInfo(CamProcSeqFile_t *m, void *v)
{
    _DrvVencProcShowDevInfo((PROC_PRINT)CamProcSeqPrintf, m, v);
    _DrvJpeProcShowDevInfo((PROC_PRINT)CamProcSeqPrintf, m, v);
}

static void _VencShowCtxInfo(CamProcSeqFile_t *m, void *v)
{
    _DrvVencProcShowCtxInfo((PROC_PRINT)CamProcSeqPrintf, m, v, g_u32CtxInfoFlag & 0xfffffff);
    _DrvJpeProcShowCtxInfo((PROC_PRINT)CamProcSeqPrintf, m, v, g_u32CtxInfoFlag >> 28);
}

static void _VencCtxInfoProcWrite(char *u8Buf, int nLen, void *v)
{
    if (!u8Buf)
    {
        DBG_ERR(299, "CtxFlag NULL params\n");
        return;
    }
    CamOsSscanf(u8Buf, "%x", &g_u32CtxInfoFlag);
    CamOsPrintf("[%s %d]Flag:0x%x\n", __FUNCTION__, 303, g_u32CtxInfoFlag);
}

static void _VencVenParaCfgProcShow(CamProcSeqFile_t *m, void *v)
{
    MI_VENC_Wrapper_Venc50ProcShowVenParaCfgPath((PROC_PRINT)CamProcSeqPrintf, m, v);
}

static void _VencVenParaCfgProcWrite(char *u8Buf, int nLen, void *v)
{
    MI_U8  au8Tag[128]  = {0};
    MI_U8  au8Path[128] = {0};
    MI_U32 u32DevId     = 0;
    MI_U32 u32ChnId     = 0;
    MI_S32 s32Ret;

    if (CamOsStrstr(u8Buf, "default_path ") && CamOsSscanf(u8Buf, "%s %s", au8Tag, au8Path) == 2)
    {
        MI_VENC_Wrapper_SetRcCfgPath(au8Path);
        return;
    }
    else if (CamOsStrstr(u8Buf, "update_path ") && CamOsSscanf(u8Buf, "%s %s %u %u", au8Tag, au8Path, &u32DevId, &u32ChnId) == 4)
    {
        s32Ret = MI_VENC_Wrapper_Venc50ProcWriteVenParaCfgUpdatePath(u32DevId, u32ChnId, au8Tag, au8Path);
    }
    else if (CamOsStrstr(u8Buf, "output_path") && CamOsSscanf(u8Buf, "%s %s %u %u", au8Tag, au8Path, &u32DevId, &u32ChnId) == 4)
    {
        s32Ret = MI_VENC_Wrapper_Venc50ProcWriteVenParaCfgOutputPath(u32DevId, u32ChnId, au8Tag, au8Path);
    }
    else
    {
        DBG_ERR(335, "Wrong tag: please cat /proc/mi_modules/mi_venc/debug_hal/ven_para_cfg to see how to use\n");
        return;
    }
    if (s32Ret)
    {
        DBG_ERR(340, "dev %u chn %u echo %s to ven para cfg failed\n", u32DevId, u32ChnId, u8Buf);
    }
}

void MI_VENC_Debug_InitProcFs(void)
{
    g_pRootHalVencDir = MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_VENC);
    if (!g_pRootHalVencDir)
    {
        return;
    }
    CamProcCreate("ven_clock", g_pRootHalVencDir, _VencVcoreClkProcShow, _VencVcoreClkProcWrite, NULL);
    CamProcCreate("jpe_clock", g_pRootHalVencDir, _VencJpeClkProcShow, _VencJpeClkProcWrite, NULL);
    CamProcCreate("dev_info", g_pRootHalVencDir, _VencShowDevInfo, NULL, NULL);
    CamProcCreate("ctx_info", g_pRootHalVencDir, _VencShowCtxInfo, _VencCtxInfoProcWrite, NULL);
    CamProcCreate("ven_para_cfg", g_pRootHalVencDir, _VencVenParaCfgProcShow, _VencVenParaCfgProcWrite, NULL);
    if (MI_VENC_DEBUG_InitProcfsParam())
    {
        g_mi_sys_internal_apis.mi_sys_Debug_InitMod(E_MI_MODULE_ID_VENC, MI_VENC_DEBUG_InitProcfsParam());
    }
}

void MI_VENC_Debug_DeinitProcFs(void)
{
    CamProcRemoveEntry("ven_clock", g_pRootHalVencDir);
    CamProcRemoveEntry("jpe_clock", g_pRootHalVencDir);
    CamProcRemoveEntry("dev_info", g_pRootHalVencDir);
    CamProcRemoveEntry("ctx_info", g_pRootHalVencDir);
    MI_VENC_DEBUG_DeInitProcfsParam();
}

void MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DEBUG_FlowId_e eFlowId)
{
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bEnableFlowStat)
    {
        MI_VENC_DEBUG_StatTimeInfo_t *pstStatTimeIntvl =
            &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astFlowStatTimeIntvl[eFlowId];

        pstStatTimeIntvl->u64CurTimeInUS = mi_sys_get_boot_time_in_ns() / 1000;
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
        pstStatTimeIntvl->u64PreTimeInUS = mi_sys_get_boot_time_in_ns() / 1000;
        pstStatTimeIntvl->bStartRecord   = TRUE;
    }
}

void MI_VENC_DEBUG_EndRecordStatTimeIntvl(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DEBUG_FlowId_e eFlowId)
{
    MI_VENC_DEBUG_StatTimeInfo_t *pstStatTimeIntvl;
    MI_BOOL                       bEnableTimeStat;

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
        pstStatTimeIntvl->u64CurTimeInUS = mi_sys_get_boot_time_in_ns() / 1000;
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

    if (eOps >= 1 || VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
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
    int i;

    for (i = 0; i < E_MI_VENC_FLOW_ID_MAX; i++)
    {
        _MI_VENC_DEBUG_InitStatTimeIntvl(&gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astFlowStatTimeIntvl[i]);
    }
}

void MI_VENC_DEBUG_InitStatTimeInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_IMPL_CHNOPS_e eOps;

    for (eOps = 0; eOps < 1; eOps++)
    {
        CamOsMemset(&gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astContentPipeDelayInUS[eOps], 0,
                    sizeof(MI_VENC_DEBUG_StatTimeInfo_t));
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astContentPipeDelayInUS[eOps].u64MinTimeInUS = -1;
    }
}

void MI_VENC_DEBUG_DumpInputBufIfOutputRaised(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_EncResult_t *pstEncResult)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (((pstEncResult->u32OutputBufUsed >= pstChnRes->u32PrevSize * 2 && pstEncResult->stFrameInfo.eRefType)
         || (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32DumpBigInEncSize
             && pstEncResult->u32OutputBufUsed >= gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32DumpBigInEncSize))
        && gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpBigIn > 0)
    {
        char   szFn[128] = {0};
        MI_U64 u64Pts    = 0;
        void * pVirtAddr;

        g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64Pts);
        CamOsSnprintf(szFn, sizeof(szFn), "%s/input_big_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.yuv",
                      gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpBigInPath, pstChnRes->stInputBufInfo.u16Width,
                      pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                      (MI_U32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
        pVirtAddr = g_mi_sys_internal_apis.mi_sys_Vmap(pstChnRes->stInputBufInfo.phyAddr[0], pstChnRes->stInputBufInfo.u32BufSize, TRUE);
        _MI_VENC_MapMemToFile(szFn, pVirtAddr, pstChnRes->stInputBufInfo.u32BufSize);
        MI_VENC_DRVCFG_MiSysVFlushInvCache(pVirtAddr, pstChnRes->stInputBufInfo.u32BufSize);
        g_mi_sys_internal_apis.mi_sys_UnVmap(pVirtAddr);
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpBigIn--;
    }
}

void MI_VENC_DEBUG_DumpInputBuf(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpIn > 0)
    {
        char   szFn[128] = {0};
        MI_U64 u64Pts    = 0;
        void * pVirtAddr;

        g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64Pts);
        if (pstChnRes->stInputBufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            CamOsSnprintf(szFn, sizeof(szFn), "%s/input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.yuv",
                          gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_U32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
            pVirtAddr = g_mi_sys_internal_apis.mi_sys_Vmap(pstChnRes->stInputBufInfo.phyAddr[0], pstChnRes->stInputBufInfo.u32BufSize, TRUE);
            _MI_VENC_MapMemToFile(szFn, pVirtAddr, pstChnRes->stInputBufInfo.u32BufSize);
            MI_VENC_DRVCFG_MiSysVFlushInvCache(pVirtAddr, pstChnRes->stInputBufInfo.u32BufSize);
            g_mi_sys_internal_apis.mi_sys_UnVmap(pVirtAddr);
        }
        else if (pstChnRes->stInputBufInfo.eBufType == E_MI_SYS_BUFDATA_FBC)
        {
            MI_PHY phyYPayload;
            void * pVirYPayload;
            MI_U32 u32SizeYPayload;
            MI_PHY phyUvPayload;
            void * pVirUvPayload;
            MI_U32 u32SizeUvPayload;
            MI_PHY phyYHeader;
            void * pVirYHeader;
            MI_U32 u32SizeYHeader;
            MI_PHY phyUvHeader;
            void * pVirUvHeader;
            MI_U32 u32SizeUvHeader;

            DBG_WRN(627,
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
            DBG_WRN(644,
                    "dev%u chn%u YPayload(0x%llx 0x%x) UvPayload(0x%llx 0x%x) YHeader(0x%llx 0x%x) UvHeader(0x%llx 0x%x)\n",
                    pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, phyYPayload, u32SizeYPayload, phyUvPayload,
                    u32SizeUvPayload, phyYHeader, u32SizeYHeader, phyUvHeader, u32SizeUvHeader);

            CamOsSnprintf(szFn, sizeof(szFn), "%s/y_payload_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin",
                          gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_U32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
            pVirYPayload = g_mi_sys_internal_apis.mi_sys_Vmap(phyYPayload, u32SizeYPayload, TRUE);
            _MI_VENC_MapMemToFile(szFn, pVirYPayload, u32SizeYPayload);
            MI_VENC_DRVCFG_MiSysVFlushInvCache(pVirYPayload, u32SizeYPayload);
            g_mi_sys_internal_apis.mi_sys_UnVmap(pVirYPayload);

            CamOsSnprintf(szFn, sizeof(szFn), "%s/uv_payload_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin",
                          gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_U32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
            pVirUvPayload = g_mi_sys_internal_apis.mi_sys_Vmap(phyUvPayload, u32SizeUvPayload, TRUE);
            _MI_VENC_MapMemToFile(szFn, pVirUvPayload, u32SizeUvPayload);
            MI_VENC_DRVCFG_MiSysVFlushInvCache(pVirUvPayload, u32SizeUvPayload);
            g_mi_sys_internal_apis.mi_sys_UnVmap(pVirUvPayload);

            CamOsSnprintf(szFn, sizeof(szFn), "%s/y_header_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin",
                          gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_U32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
            pVirYHeader = g_mi_sys_internal_apis.mi_sys_Vmap(phyYHeader, u32SizeYHeader, TRUE);
            _MI_VENC_MapMemToFile(szFn, pVirYHeader, u32SizeYHeader);
            MI_VENC_DRVCFG_MiSysVFlushInvCache(pVirYHeader, u32SizeYHeader);
            g_mi_sys_internal_apis.mi_sys_UnVmap(pVirYHeader);

            CamOsSnprintf(szFn, sizeof(szFn), "%s/uv_header_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin",
                          gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_U32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
            pVirUvHeader = g_mi_sys_internal_apis.mi_sys_Vmap(phyUvHeader, u32SizeUvHeader, TRUE);
            _MI_VENC_MapMemToFile(szFn, pVirUvHeader, u32SizeUvHeader);
            MI_VENC_DRVCFG_MiSysVFlushInvCache(pVirUvHeader, u32SizeUvHeader);
            g_mi_sys_internal_apis.mi_sys_UnVmap(pVirUvHeader);
        }
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpIn--;
    }
}

void MI_VENC_DEBUG_DumpOutputBuf(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, void *pVir, MI_U32 u32Size)
{
    MI_U64                 u64Pts    = 0;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bStartDumpOut)
    {
        char                          szFn[128] = {0};
        MI_VENC_CORE_BufFullRecord_t *pstRecord;
        MI_VENC_CORE_BufFullRecord_t *pstTmpRecord;

        if (MI_VENC_CORE_IsJpegDevice(VeDev))
        {
            g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64Pts);
            CamOsSnprintf(szFn, sizeof(szFn), "%s%llu.jpg", gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpOutPath, u64Pts);
        }
        else
        {
            CamOsSnprintf(szFn, sizeof(szFn), "%s", gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpOutPath);
        }
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstRecord, pstTmpRecord,
                                        &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->list_head_record_buf_full,
                                        list_entry_record_buf_full)
        {
            CAM_OS_LIST_DEL_INIT(&pstRecord->list_entry_record_buf_full);
            _MI_VENC_MapMemToFile(szFn, pstRecord->VA_In_Kernel, pstRecord->u32Length);
            CamOsMemRelease(pstRecord);
        }
        if (u32Size)
        {
            _MI_VENC_MapMemToFile(szFn, pVir, u32Size);
        }
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut--;
        if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut == 0)
        {
            gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bStartDumpOut = FALSE;
            DBG_WRN(742, "dev%u chn%u finish to dump output\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        }
    }
}

void MI_VENC_DEBUG_ShowOutInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bEnableDumpRecordInfo)
    {
        CamOsPrintf("dev%u chn%u show output record info\n", VeDev, VeChn);
        g_mi_sys_internal_apis.mi_sys_RingPool_DumpRecordInfo(pstChnRes->hRingPoolHandle);
    }
}

void MI_VENC_DEBUG_DumpCustMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *        pstChnRes;
    MI_U32                         index;
    MI_U64                         u64pts = 0;
    MI_PHY                         phyAddr;
    MI_U32                         u32BufSize;
    MI_VENC_CORE_CustomerMapInfo_t stCustomerMapInfo;
    char                           szFn[128];
    void *                         pVirAddr;

    if (!gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpCustMap)
    {
        return;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    for (index = 0; index < 3; index++)
    {
        if (pstChnRes->stCustMap[index].eState == E_MI_VENC_CUSTOM_MAP_BUFSTATE_HW_USE)
        {
            break;
        }
    }
    if (index >= 3)
    {
        DBG_WRN(791, "can't find available map\n");
        return;
    }

    g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64pts);
    CamOsMemset(&stCustomerMapInfo, 0, sizeof(stCustomerMapInfo));
    stCustomerMapInfo.u32PicWidth  = *pstChnRes->stCtx.pu32W;
    stCustomerMapInfo.u32PicHeight = *pstChnRes->stCtx.pu32H;
    MI_VENC_CORE_GetCustomMapSize(pstChnRes, &stCustomerMapInfo);
    pVirAddr = pstChnRes->stCustMap[index].pVirAddr;
    if (!pVirAddr)
    {
        DBG_ERR(808, "Chn%d cust map:%d un-maped\n", pstChnRes->u32ChnId, index);
        return;
    }
    phyAddr    = pstChnRes->stCustMap[index].phyAddr;
    u32BufSize = stCustomerMapInfo.u32CustmapSize;
    CamOsSnprintf(szFn, sizeof(szFn), "%s/cust_map_dev%02d_chn%02d_seq%03d_pts%x_%d.bin",
                  gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpCustMapPath, pstChnRes->pstDevRes->u32DevId,
                  pstChnRes->u32ChnId, (MI_U32)pstChnRes->u64SeqNum, (MI_U32)u64pts, index);
    DBG_WRN(816, "dump CustMap%d phy[0x%llx] virt[0x%px] size[0x%x]\n", index, phyAddr, pVirAddr, u32BufSize);
    _MI_VENC_MapMemToFile(szFn, pVirAddr, u32BufSize);
    gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpCustMap--;
}

void MI_VENC_DEBUG_UpdateForceResetFrameCount(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bForceReset)
    {
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetTotalCount++;
    }
}

MI_BOOL MI_VENC_DEBUG_NeedForceReset(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *  pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_TaskInfo_t *pstFirstTaskInfoOfChn;
    MI_VENC_CORE_TaskInfo_t *pstFirstTaskInfoOfDev;

    pstFirstTaskInfoOfChn = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_CORE_TaskInfo_t, list_entry_task_info);
    pstFirstTaskInfoOfDev = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->pstDevRes->list_head_task_info_of_device, MI_VENC_CORE_TaskInfo_t,
                                                    list_entry_task_info_of_device);
    if (pstFirstTaskInfoOfChn == pstFirstTaskInfoOfDev && gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bForceReset
        && gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetTotalCount
                   % gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetCriticalCount
               == 0)
    {
        CamOsPrintf("[%s %d]u32ForceReset Count=%d,%d\n", __FUNCTION__, 857,
                    gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetTotalCount,
                    gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetCriticalCount);
        return TRUE;
    }
    return FALSE;
}

MI_BOOL MI_VENC_DEBUG_IsProcfsEnableRecover(mi_venc_DevId_e eDevId)
{
    return gp_stVencModuleParam->pstDbgFsDevInfo[eDevId]->s32EnableRecover > 0;
}

void MI_VENC_DEBUG_DumpMhalRegWhenHang(mi_venc_DevId_e eDevId) {}

MI_S32 MI_VENC_DEBUG_AllocDevDbgFsInfoHandle(MI_VENC_DEV VeDev)
{
    if ((MI_U32)VeDev >= MI_VENC_DEBUG_DEV_NUM)
    {
        DBG_ERR(899, "Invalid device id:%d\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if (!gp_stVencModuleParam->pstDbgFsDevInfo[VeDev])
    {
        gp_stVencModuleParam->pstDbgFsDevInfo[VeDev] = CamOsMemAlloc(sizeof(MI_VENC_DEBUG_DbgFsDevInfo_t));
        if (!gp_stVencModuleParam->pstDbgFsDevInfo[VeDev])
        {
            DBG_WRN(908, "dev%u g_pstDbgFsDevInfo mem alloc failed\n", VeDev);
            return MI_ERR_VENC_NOMEM;
        }
        CamOsMemset(gp_stVencModuleParam->pstDbgFsDevInfo[VeDev], 0, sizeof(MI_VENC_DEBUG_DbgFsDevInfo_t));
    }
    gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->s32EnableRecover = 1;
    return MI_SUCCESS;
}

void MI_VENC_DEBUG_FreeDevDbgFsInfoHandle(MI_VENC_DEV VeDev)
{
    if ((MI_U32)VeDev >= MI_VENC_DEBUG_DEV_NUM)
    {
        DBG_ERR(924, "Invalid device id:%d\n", VeDev);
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
    if ((MI_U32)VeDev >= MI_VENC_DEBUG_DEV_NUM)
    {
        DBG_ERR(941, "Invalid device id:%d\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(947, "Invalid channel id:%d\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    if (!gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn])
    {
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn] = CamOsMemAlloc(sizeof(MI_VENC_DEBUG_DbgFsChnInfo_t));
        if (!gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn])
        {
            DBG_WRN(957, "dev%u chn%d g_pstDbgFsChnInfo mem alloc failed\n", VeDev, VeChn);
            return MI_ERR_VENC_NOMEM;
        }
        CamOsMemset(gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn], 0, sizeof(MI_VENC_DEBUG_DbgFsChnInfo_t));
    }
    return MI_SUCCESS;
}

void MI_VENC_DEBUG_FreeChnDbgFsInfoHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if ((MI_U32)VeDev >= MI_VENC_DEBUG_DEV_NUM)
    {
        DBG_ERR(972, "Invalid device id:%d\n", VeDev);
        return;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(978, "Invalid channel id:%d\n", VeChn);
        return;
    }
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn])
    {
        CamOsMemRelease(gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]);
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn] = NULL;
    }
}

void MI_VENC_DEBUG_SetStartDumpOut(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut)
    {
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bStartDumpOut = TRUE;
    }
}

void MI_VENC_DEBUG_InitBufferFullRecordList(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    CAM_OS_INIT_LIST_HEAD(&gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->list_head_record_buf_full);
}

void MI_VENC_DEBUG_AddBufferFullRecord(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, struct CamOsListHead_t *pListHead)
{
    CAM_OS_LIST_ADD_TAIL(pListHead, &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->list_head_record_buf_full);
}

void MI_VENC_DEBUG_DelBufferFullRecord(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut > 0)
    {
        MI_VENC_CORE_BufFullRecord_t *pstRecord;
        MI_VENC_CORE_BufFullRecord_t *pstTmpRecord;

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstRecord, pstTmpRecord,
                                        &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->list_head_record_buf_full,
                                        list_entry_record_buf_full)
        {
            CAM_OS_LIST_DEL_INIT(&pstRecord->list_entry_record_buf_full);
            CamOsMemRelease(pstRecord);
        }
    }
}

MI_BOOL MI_VENC_DEBUG_IsDropInputTask(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bDropInputTask;
}

MI_BOOL MI_VENC_DEBUG_IsDropOutputTask(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bDropOutputTask;
}

MI_BOOL MI_VENC_DEBUG_IsDumpOut(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut > 0;
}

MI_BOOL MI_VENC_DEBUG_IsFrcChangedDumpMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpIn > 0
           || gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut > 0
           || gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpBigIn > 0
           || gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpCustMap > 0;
}

MI_BOOL MI_VENC_DEBUG_IsDbgSupFrmInfoMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DbgSupFrm > 1;
}

MI_BOOL MI_VENC_DEBUG_IsDbgSupFrmWrnMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DbgSupFrm > 0;
}

MI_BOOL MI_VENC_DEBUG_IsDbgFrmLostInfoMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DbgFrmLost > 1;
}

MI_BOOL MI_VENC_DEBUG_IsDbgFrmLostWrnMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DbgFrmLost > 0;
}
